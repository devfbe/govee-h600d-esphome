# First install, without opening the bulb

The bulb asks Govee for updates over plain HTTP. You answer that question yourself, on your own
network, for your own bulb.

```mermaid
sequenceDiagram
    participant B as Bulb (Govee 1.00.14)
    participant D as Your DNS
    participant W as Your web server
    B->>D: app.govee.com?
    D-->>B: address of your web server
    Note over B: 3 to 4 minutes after joining the Wi-Fi
    B->>W: POST /device/rest/devices/v1/wifiCheckVersion
    W-->>B: update 1.00.15, URL, size, checksum
    B->>W: GET the image (1 to 2 minutes)
    Note over B: writes the free slot, verifies the checksum
    Note over B: light off for about a minute, then restart
    B->>B: ESPHome runs
```

> [!WARNING]
> Only for bulbs you own. The warranty is gone, and in the worst case so is the bulb.
> Tested with **H600D, hardware 4.01.00, firmware 1.00.14**. Other Govee models can have other chips,
> pins and current limits: do not install this image on them. **Start with one bulb.**

Example addresses, replace them everywhere: `192.168.1.10` is your web server, `192.168.1.50` the bulb.

## 1. Build

```bash
scripts/make-secrets.sh
scripts/build.sh
```

`build.sh` stops if the partition table is not at `0xC000`. Never install an image that fails this check:
the bulb would restart forever.

## 2. Web server

```bash
sudo cp first-install/nginx-govee.conf /etc/nginx/conf.d/govee.conf
sudo nano /etc/nginx/conf.d/govee.conf        # "allow" = the address of your bulb
sudo first-install/prepare.sh .esphome/build/h600d/build/firmware.ota.bin 192.168.1.10 /srv/govee
sudo nginx -t && sudo systemctl reload nginx
```

`prepare.sh` checks the image and writes both answers, "no update" and "update". The server keeps
saying "no update" for now. The bulb downloads the image by IP address, so this site has to be the
default on port 80.

The image contains your Wi-Fi password and all keys, and it crosses your network once without encryption.
That is why the web server hands it to the one bulb only. Convert several bulbs at once by adding one
`allow` line for each.

## 3. DNS

Pick one, ideally for this one bulb only.

**AdGuard Home**, custom filtering rule:

```
|app.govee.com^$client=192.168.1.50,dnsrewrite=192.168.1.10
```

**dnsmasq**, for all devices:

```
address=/app.govee.com/192.168.1.10
```

**Pi-hole**, for all devices: Settings → Local DNS Records, `app.govee.com` → `192.168.1.10`

If the bulb is on its own network, let it reach the web server. nftables, forward chain:

```
ip saddr 192.168.1.50 ip daddr 192.168.1.10 tcp dport 80 accept
```

## 4. Dry run

On the web server itself:

```bash
curl -s -X POST -d '{}' http://127.0.0.1/device/rest/devices/v1/wifiCheckVersion
# expected: ... "needUpdate":false ...
```

Cut the bulb's power briefly and watch the log. The question has to arrive after 3 to 4 minutes. If it
does not, DNS or the firewall is wrong, and nothing has happened yet.

```bash
sudo tail -f /var/log/nginx/govee.log
sudo tcpdump -ni any -A host 192.168.1.50 and tcp port 80   # must show H600D and 4.01.00
```

## 5. Go

```bash
sudo cp /srv/govee/update.json /srv/govee/wifiCheckVersion.json
```

1. Cut the power briefly once more, then **leave it on**. The bulb comes back at its old brightness.
2. The question comes after 3 to 4 minutes, the download takes 1 to 2 minutes. It is complete when the
   log shows `GET ... 206` with the full size.
3. Go back to "no update" right away:
   `sudo cp /srv/govee/no-update.json /srv/govee/wifiCheckVersion.json`
4. Switch the light off **in the app or smart home, not at the wall**. After about a minute the bulb
   restarts and comes on in warm white at 10 %. That is ESPHome.

If the check fails, the bulb retries up to 10 times, 10 seconds apart, and then again after about 4 hours.

## 6. Home Assistant

Settings → Devices & services: the bulb is discovered on its own. The key is `api_key` from
`secrets.yaml`. Then try every colour once: `scripts/bulbs.sh colors 192.168.1.50`

## 7. Clean up

```bash
sudo rm -r /srv/govee /etc/nginx/conf.d/govee.conf    # the image contains your Wi-Fi password
sudo systemctl reload nginx
```

Remove the DNS entry and the firewall rule as well. Later updates go straight to the bulb with
`scripts/update.sh`.

## If something goes wrong

| What you see | What happens |
|---|---|
| ESPHome crashes | After 5 crashes the bulb starts the firmware in the other slot. Right after the install that is Govee's. The server must say "no update" by then, or the bulb installs the image again. |
| No Wi-Fi | After 90 seconds the bulb opens its own network `h600d-xxxxxx`. Join with `ap_password`, open `http://192.168.4.1`. |
| Neither | The only way left is a cable, which means opening the bulb. **There is mains voltage inside.** |

The first ESPHome update overwrites Govee's firmware in the other slot. Let the bulb run for a while before that.
