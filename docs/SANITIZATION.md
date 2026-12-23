# Copy preparation changes

Source logic was retained for review. Embedded passwords, Wi-Fi identities in examples, cloud project/document identities, recipient numbers, VPN addresses and recorded GPS samples were replaced or removed where present. No behavior fixes were silently applied. Text copies use UTF-8 and normalized newlines. Binary hardware exports were copied byte-for-byte.

Changed/sanitized copies:

- `firmware/stand_last/stand_last.ino`
- `examples/smart_stand_iot/smart_stand_iot.ino`
- `examples/sdcard_upload_DAC_OLED/sdcard_upload_DAC_OLED.ino`
- `examples/upload_on_SD_CARD/upload_on_SD_CARD.ino`
- `examples/upload_on_SD_CARD_and_play_on_dac/upload_on_SD_CARD_and_play_on_dac.ino`
- `archive/modular-rewrite/Smart_Stand/config/config.h`
- `archive/tessssst/tessssst.ino`
- `archive/tft-pi-prototype/smart_stand/smart_stand.ino`

Arduino sketch folders were arranged to match their main `.ino` name. The merged Ayn sketch originally lacked a nearby `webPage.h`; its matching provisioning header was copied from `AYN/integrates/`. Dependency versions remain unpinned unless locally observed.

The primary sketch now selects ignored `config.local.h` when available, otherwise `config.example.h`. Its AP password and, for Ayn, Firestore endpoints use these configuration macros. This is configuration extraction only; the runtime findings remain unfixed.
