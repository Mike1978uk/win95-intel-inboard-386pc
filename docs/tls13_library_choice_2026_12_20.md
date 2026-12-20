# TLS 1.3 library choice for the Pico 2 W proxy (2026-12-20)

Recommendation: mbedTLS 3.6 LTS (Apache-2.0, ships in the pico-sdk, stable TLS 1.3 client, SHA-256 accelerator hook). wolfSSL is the fallback if a measured build of mbedTLS does not fit.
No source gives a measured per-connection RAM figure for a TLS 1.3 client on either library. Build both on the chip and read the heap before committing.
BearSSL cannot do TLS 1.3. BlueSCSI PR 464 also uses BearSSL, not another library.

## 1. TLS 1.3 client status

- BearSSL: no TLS 1.3. Its own page lists the handshake, record format, RSA-PSS and EdDSA as missing, and warns full support may need dynamic allocation. https://www.bearssl.org/tls13.html
- BlueSCSI PR 464 (jcs) imports BearSSL 0.6, loads roots from the SD card (full OpenBSD cert.pem = about 58 KB heap), runs BearSSL on core 1 with a 12 KB stack because it needs over 5 KB of stack, and is Pico 2 only. https://github.com/BlueSCSI/BlueSCSI-v2/pull/464
- mbedTLS: TLS 1.3 fully supported from 3.6.0; earlier releases marked it experimental. https://docs.espressif.com/projects/esp-idf/en/v5.3/esp32/api-reference/protocols/mbedtls.html
- mbedTLS 4.0.0 (Oct) exists; 4.3.0 is current. Crypto moved to TF-PSA-Crypto; TLS and X.509 stay in mbedtls. https://github.com/Mbed-TLS/mbedtls/releases
- 3.6.x support ends 28 March 2027; 4.1.x LTS runs to at least March 2029. Same page.
- mbedTLS 4.0 drops `MBEDTLS_xxx_ALT` replacement (hardware hooks go through PSA drivers) and several TLS 1.2 key exchanges (static ECDH, RSA, DHE); ECDHE-RSA/ECDSA stay. https://git.trustedfirmware.org/plugins/gitiles/mirror/mbed-tls.git/+/e5862c04940b07a7c4f871e63715fcce00bf14a3%5E%21 and https://www.trustedfirmware.org/docs/MbedTLSTechForum2024-12-02.pdf
- pico-sdk bundles mbedTLS as submodule `lib/mbedtls` from https://github.com/Mbed-TLS/mbedtls.git (https://raw.githubusercontent.com/raspberrypi/pico-sdk/master/.gitmodules). master pins commit 0bebf8b (https://github.com/raspberrypi/pico-sdk/tree/master/lib). Not found: the release tag of that commit and whether pico-sdk 2.x pins 3.6.x. Check with `git describe --tags` in the submodule.
- wolfSSL: TLS 1.3 client supported since 4.x; the RP2350 port README is at https://github.com/wolfSSL/wolfssl/tree/master/wolfcrypt/src/port/rpi_pico. Not found: a dated TLS 1.3 client statement for the Pico.
- tlse: lists TLS 1.3 but "client-side TLS 1.3 support is experimental", no 0-RTT. Public domain/BSD/MIT. https://github.com/eduardsui/tlse . Not recommended for a proxy.

## 2. RAM per connection

Not found: a measured TLS 1.3 client figure for mbedTLS 3.6 or wolfSSL. What exists:

- mbedTLS: incoming and outgoing record buffers are static, sized by `MBEDTLS_SSL_IN_CONTENT_LEN` and `MBEDTLS_SSL_OUT_CONTENT_LEN`; the default is 16 KB each. The in buffer must hold the largest handshake message (cert chains "a few KB"). https://mbed-tls.readthedocs.io/en/latest/kb/how-to/controlling_package_size/
- mbedTLS lets the client ask the server for a smaller record with `mbedtls_ssl_conf_max_frag_len()` (512 to 4096). Only usable if the server honours it. Same page.
- mbedTLS: the in buffer limit is 16384; config check rejects larger. https://mbed-tls.readthedocs.io/projects/api/en/v3.6.2/api/file/ssl_8h/
- Espressif measured an HTTPS example at 42196 B heap with default buffers and 22013 B with dynamic TX/RX buffers (ESP32-C6, not TLS 1.3 specific, subject to change). https://docs.espressif.com/projects/esp-idf/en/v5.3.6/api-reference/protocols/mbedtls.html . Dynamic buffers are an ESP-IDF patch; not found in upstream mbedTLS.
- wolfSSL: vendor says 1 to 36 KB runtime memory per session (2015 resource-use flyer, not TLS 1.3 specific). https://www.wolfssl.com/files/flyers/wolfssl_resource_use.pdf and https://wolfssl.com/products/wolfssl/
- wolfSSL `WOLFSSL_SMALL_STACK` aims at about 1 KB of stack by moving buffers to the heap. https://www.wolfssl.com/wolfssl-smallstack-size-reduction/ . It trades stack for heap, so heap peak does not fall.
- wolfSSL max fragment length: the client may ask; a server that lacks the extension ignores it. RFC 8449 record_size_limit is the newer mechanism. Same search results: https://www.wolfssl.com/docs/wolfssl-manual/ch4/ . Not found: exact wolfSSL buffer sizes when the server ignores it.
- Forum report of 8 to 9 KB per connection is PSK DTLS 1.3, not a certificate client. https://wolfssl.com/forums/post7132.html
- Many servers ignore max fragment length, so assume a 16 KB inbound record may arrive in both libraries. Per-connection floor is then about 16 KB in plus the out buffer plus handshake and certificate state. This is an inference, not a measurement.
- BearSSL today: about 23 KB per connection (owner measurement, not sourced here).
- Knobs to apply either way: ECC-only suites, no RSA key generation, no server code, no session tickets kept, certificate chain parsed and dropped.

## 3. Flash

- wolfSSL "tinytls13" profile: 30.8 KB flash on Cortex-M33, but TLS 1.3 only, X25519, AES-128-GCM, SHA-256, no X.509. Vendor claim. https://www.wolfssl.com/?p=48314
- wolfSSL PSK-only TLS 1.3 below 50 KB. https://www.wolfssl.com/?p=37370
- Not found: flash for a TLS 1.2+1.3 client with X.509, RSA, ECDSA, AES-GCM and ChaCha20-Poly1305 in either library. Expect a few hundred KB at most; with about 1 MB spare flash this is not the constraint. This is an estimate.

## 4. Hardware acceleration on RP2350

- pico-sdk implements mbedTLS SHA-256 on the RP2350 accelerator when `MBEDTLS_SHA256_ALT` is defined; DMA option `PICO_MBEDTLS_SHA256_ALT_USE_DMA`. Also supplies `mbedtls_hardware_poll` from `pico/rand.h`. https://github.com/raspberrypi/pico-sdk/blob/master/src/rp2_common/pico_mbedtls/pico_mbedtls.c
- Only one SHA-256 computation can run at a time on the accelerator. https://codex.ac6.fr/Zephyr/xref/hal_rpi_pico-latest/src/rp2_common/pico_sha256/include/pico/sha256.h . Two simultaneous connections need a software fallback or a lock; not found how pico_mbedtls handles this.
- pico-sdk 2.1.1 fixed cleanup of RP2350 SHA-256 state in `mbedtls_sha256_free()`. https://github.com/raspberrypi/pico-sdk/releases/tag/2.1.1
- wolfSSL: RNG uses the RP2350 TRNG via the Pico SDK (5.7.6). SHA-256 hardware is not used: it only takes 64-byte blocks and cannot return intermediate hashes. https://github.com/wolfSSL/wolfssl/tree/master/wolfcrypt/src/port/rpi_pico and https://www.wolfssl.com/a-slice-of-security-for-the-raspberry-pi-pico/
- Neither library has AES or public-key acceleration here (the RP2350 has none). Not found a source stating this; it follows from the chip.

## 5. Licence

- BlueSCSI-v2 is GPLv3. https://github.com/BlueSCSI/BlueSCSI-v2/blob/main/LICENSE
- mbedTLS: Apache-2.0 (also GPL-2.0-or-later offered). Not fetched; confirm at https://github.com/Mbed-TLS/mbedtls/blob/development/LICENSE . Apache-2.0 is GPLv3-compatible.
- wolfSSL: GPLv3 (not GPLv2; wolfSentry is the GPLv2 one), or commercial at $7,500 per product. https://www.wolfssl.com/license/
- Consequence: both can go into a GPLv3 BlueSCSI tree. The wolfSSL commercial fee matters only if a closed build is shipped. Any other user of the firmware inherits GPLv3 with wolfSSL; mbedTLS keeps the choice open.
- No GPL exception is listed by wolfSSL. Same page.

## 6. XPModernNetwork

- Replaces XP's `schannel.dll` with a build using wolfSSL 5.9.4 (TLS 1.2/1.3), client side only, built without a C runtime. https://github.com/r57zone/XPModernNetwork
- Chain is verified by wolfSSL against the Windows ROOT store plus optional `schannel-roots.pem`. Same page.
- Because XP's crypt32 cannot verify ECDSA, the DLL hands back a stand-in certificate (same subject, dates, SANs) signed RSA/SHA-1 by a local CA created on the machine. Same page.
- Reusable idea for the proxy: the proxy is the TLS endpoint for the 1980s PC, so it needs no re-signing unless the PC speaks TLS to it. Plain HTTP between PC and proxy avoids the local CA and its private-key risk.
- Not reusable: the code (Windows DLL). Not found: any proxy or embedded code in the repo.

## 7. Certificate store size

- PR 464 loads the full OpenBSD cert.pem: about 58 KB heap. https://github.com/BlueSCSI/BlueSCSI-v2/pull/464
- Options, all design suggestions not sourced: keep roots on the SD card and parse one at a time by issuer name; trust only the roots of the sites the owner uses (a handful, a few KB); pin the server leaf or intermediate public key per host; or verify on a PC helper and make the proxy trust that helper (loses end-to-end checking).
- Chain verification needs the intermediate certificates from the server, which TLS 1.3 sends in the handshake; these count toward the inbound buffer.
