<?php
namespace App\Libraries;

/** Signed NPC leases issued only after the panel's existing key/device checks succeed. */
final class BuyerSession
{
    private \OpenSSLAsymmetricKey $key;
    private string $keyId;

    public function __construct(string $path)
    {
        $real = realpath($path);
        $panel = realpath(ROOTPATH);
        $web = realpath((string) ($_SERVER['DOCUMENT_ROOT'] ?? ''));
        if (!$real || !$panel || str_starts_with($real, rtrim($panel, DIRECTORY_SEPARATOR) . DIRECTORY_SEPARATOR)
            || ($web && str_starts_with($real, rtrim($web, DIRECTORY_SEPARATOR) . DIRECTORY_SEPARATOR))) {
            throw new \RuntimeException('Configure a signing key outside the panel and document roots.');
        }
        $key = @openssl_pkey_get_private((string) file_get_contents($real));
        $details = $key ? openssl_pkey_get_details($key) : false;
        if (!$key || !$details || $details['type'] !== OPENSSL_KEYTYPE_RSA || $details['bits'] < 3072) {
            throw new \RuntimeException('A matching RSA3072 signing key is required.');
        }
        $der = base64_decode(preg_replace('/-----[^-]+-----|\s/', '', $details['key']), true);
        if ($der === false) throw new \RuntimeException('Invalid signing root.');
        $this->key = $key;
        $this->keyId = hash('sha256', $der);
    }

    public static function request(array $post): array
    {
        foreach (['protocol', 'game', 'build', 'user_key', 'serial', 'nonce'] as $field) {
            if (!isset($post[$field]) || !is_string($post[$field])) throw new \InvalidArgumentException('Malformed request.');
        }
        if ($post['protocol'] !== '2' || $post['game'] !== 'CODMGR' || $post['build'] !== '1'
            || !preg_match('/\A[A-Za-z0-9_-]{1,128}\z/D', $post['user_key'])
            || !preg_match('/\A[A-Za-z0-9-]{8,64}\z/D', $post['serial'])
            || !preg_match('/\A[0-9a-f]{64}\z/D', $post['nonce'])) {
            throw new \InvalidArgumentException('Malformed request or unsupported client.');
        }
        return $post;
    }

    public function issue(array $request, int $expiry): array
    {
        $request = self::request($request);
        $now = time();
        if ($expiry <= $now || $expiry > 253402300799) throw new \InvalidArgumentException('Expired or invalid key.');
        // This buyer edition uses the panel's paid keys; all native capabilities require this lease.
        $payload = implode('|', ['v2', 'CODMGR', '1', $request['user_key'], $request['serial'], $request['nonce'],
            (string) $now, (string) min($now + 180, $expiry), (string) $expiry, '7', $this->keyId]);
        if (!openssl_sign($payload, $signature, $this->key, OPENSSL_ALGO_SHA256)) throw new \RuntimeException('Signing unavailable.');
        return ['status' => true, 'data' => ['payload' => $payload, 'sig' => base64_encode($signature), 'tier' => 'premium']];
    }
}
