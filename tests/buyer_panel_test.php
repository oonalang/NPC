<?php
namespace {
    if ($argc !== 3) exit("Usage: php buyer_panel_test.php PRIVATE_KEY RESULT_JSON\n");
    define('ROOTPATH', sys_get_temp_dir() . '/npc-panel-fixture/');
    @mkdir(ROOTPATH, 0700);
    $keyPath = $argv[1];
    $timezone = 'UTC';
    function env($name, $fallback = '') { global $keyPath; return $name === 'onlineLib.signingKeyPath' ? $keyPath : $fallback; }
    function config($name) { global $timezone; return (object) ['appTimezone' => $timezone]; }
    function log_message(...$unused) {}
    function check($condition, $label) { if (!$condition) throw new \RuntimeException($label); echo "PASS: $label\n"; }
    class RequestFixture { public function __construct(public array $post) {} public function getPost() { return $this->post; } }
    class ResponseFixture {
        public array $body = [], $headers = []; public int $status = 200;
        public function setHeader($key, $value) { $this->headers[$key] = $value; return $this; }
        public function setJSON($body) { $this->body = $body; return $this; }
        public function getJSON() { return json_encode($this->body, JSON_THROW_ON_ERROR); }
        public function setStatusCode($code) { $this->status = $code; return $this; }
    }
}
namespace App\Controllers {
    class Connect {
        public static array $result = []; public static int $checks = 0;
        protected $request, $response;
        public function __construct(array $post) { $this->request = new \RequestFixture($post); $this->response = new \ResponseFixture(); }
        public function index_post() { ++self::$checks; return $this->response->setJSON(self::$result); }
    }
}
namespace {
    require dirname(__DIR__) . '/server/buyer-panel/app/Libraries/BuyerSession.php';
    require dirname(__DIR__) . '/server/buyer-panel/app/Controllers/LauncherConnect.php';
    use App\Controllers\Connect;
    use App\Controllers\LauncherConnect;
    $post = ['protocol' => '2', 'game' => 'CODMGR', 'build' => '1', 'user_key' => 'BUYER_TEST',
        'serial' => '12345678-1234-1234-1234-123456789012', 'nonce' => str_repeat('a', 64)];
    $expiry = time() + 3600;
    Connect::$result = ['status' => true, 'data' => ['EXP' => gmdate('Y-m-d H:i:s', $expiry), 'token' => 'legacy']];
    $response = (new LauncherConnect($post))->index_post();
    check($response->status === 200 && $response->body['status'] === true, 'Validated panel key receives a signed lease');
    $data = $response->body['data']; $parts = explode('|', $data['payload']);
    check(count($parts) === 11 && array_slice($parts, 0, 6) === ['v2', 'CODMGR', '1', $post['user_key'], $post['serial'], $post['nonce']], 'Lease binds key, device, nonce, product and build');
    check((int) $parts[7] - (int) $parts[6] === 180 && (int) $parts[8] === $expiry && $parts[9] === '7', 'Lease lifetime, paid capabilities and real key expiry');
    $key = openssl_pkey_get_private(file_get_contents($keyPath)); $public = openssl_pkey_get_details($key)['key'];
    check(openssl_verify($data['payload'], base64_decode($data['sig'], true), $public, OPENSSL_ALGO_SHA256) === 1, 'Lease signature verifies under the buyer public root');
    check(!isset($data['token']) && $response->headers['Cache-Control'] === 'no-store', 'Signed response replaces legacy tokens and disables caching');
    file_put_contents($argv[2], json_encode($response->body, JSON_THROW_ON_ERROR));
    foreach (['Suspended Key', 'Expired Key', 'Max Device Reached', 'Panel maintenance'] as $reason) {
        Connect::$result = ['status' => false, 'reason' => $reason];
        $response = (new LauncherConnect($post))->index_post();
        check($response->body === Connect::$result, 'Existing panel rejection preserved: ' . $reason);
    }
    $before = Connect::$checks;
    $invalid = $post; $invalid['nonce'] = str_repeat('a', 63);
    check((new LauncherConnect($invalid))->index_post()->status === 400 && Connect::$checks === $before, 'Malformed nonce rejected before device/expiry mutation');
    $invalid = $post; $invalid['protocol'] = '1';
    check((new LauncherConnect($invalid))->index_post()->status === 400, 'No legacy fallback on signed login route');
    $oldPath = $keyPath; $keyPath = ROOTPATH . 'missing-private.pem';
    check((new LauncherConnect($post))->index_post()->status === 503 && Connect::$checks === $before, 'Missing or public signing key rejected before key mutation');
    $keyPath = $oldPath;
    Connect::$result = ['status' => true, 'data' => ['EXP' => gmdate('Y-m-d H:i:s', time() - 1)]];
    check((new LauncherConnect($post))->index_post()->status === 503, 'Expired panel result cannot produce a lease');
    $timezone = 'Asia/Manila'; $shortExpiry = time() + 30;
    Connect::$result = ['status' => true, 'data' => ['EXP' => (new \DateTimeImmutable('@' . $shortExpiry))->setTimezone(new \DateTimeZone($timezone))->format('Y-m-d H:i:s')]];
    $parts = explode('|', (new LauncherConnect($post))->index_post()->body['data']['payload']);
    check((int) $parts[7] === $shortExpiry && (int) $parts[8] === $shortExpiry, 'Panel timezone and near-expiry lease cap are preserved');
}
