<?php
namespace App\Controllers;

use App\Libraries\BuyerSession;

/** Adds NPC's signed protocol without changing /connect for existing clients. */
final class LauncherConnect extends Connect
{
    public function index_post()
    {
        $this->response->setHeader('Cache-Control', 'no-store');
        try {
            $request = BuyerSession::request((array) $this->request->getPost());
            $signer = new BuyerSession((string) env('onlineLib.signingKeyPath', ''));
        } catch (\InvalidArgumentException $error) {
            return $this->response->setStatusCode(400)->setJSON(['status' => false, 'reason' => $error->getMessage()]);
        } catch (\Throwable $error) {
            log_message('error', 'NPC signing configuration unavailable.');
            return $this->response->setStatusCode(503)->setJSON(['status' => false, 'reason' => 'Signed login is not configured.']);
        }

        // Keep maintenance, active status, expiry, first-use duration, and device limits in one place.
        $response = parent::index_post();
        try {
            $body = json_decode($response->getJSON(), true, 32, JSON_THROW_ON_ERROR);
            if (($body['status'] ?? false) !== true) return $response;
            $expiryText = $body['data']['EXP'] ?? null;
            if (!is_string($expiryText) || !preg_match('/\A\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}\z/D', $expiryText))
                throw new \RuntimeException('Panel expiry unavailable.');
            $timezone = new \DateTimeZone(config('App')->appTimezone ?: 'UTC');
            $expiry = \DateTimeImmutable::createFromFormat('!Y-m-d H:i:s', $expiryText, $timezone);
            if (!$expiry || $expiry->format('Y-m-d H:i:s') !== $expiryText) throw new \RuntimeException('Panel expiry invalid.');
            return $this->response->setJSON($signer->issue($request, $expiry->getTimestamp()));
        } catch (\Throwable $error) {
            log_message('error', 'NPC signed login could not be issued.');
            return $this->response->setStatusCode(503)->setJSON(['status' => false, 'reason' => 'Signed login is temporarily unavailable.']);
        }
    }
}
