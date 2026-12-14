# Sources

Fetched 2026-12-14. Exact copies. Licence: GPL-2.0(-or-later) per the SPDX
headers. Read for understanding only; not copied into firmware.

Base: https://raw.githubusercontent.com/torvalds/linux/master/

| File | URL suffix |
|---|---|
| asix.h | drivers/net/usb/asix.h |
| asix_common.c | drivers/net/usb/asix_common.c |
| asix_devices.c | drivers/net/usb/asix_devices.c |
| ax88172a.c | drivers/net/usb/ax88172a.c (AX88172A only; not relevant to AX88772) |
| usbnet.h | include/linux/usb/usbnet.h |

Line numbers in AX88772_NOTES.md refer to these copies (master, 2026-12-14).

## ASIX PDF

- AX88772C_Product_Introduction_v1.13.pdf: https://www.asix.com.tw/en/support/download/file/1756
  The product page (https://www.asix.com.tw/en/product/USBEthernet/High-Speed_USB_Ethernet/AX88772C)
  labels this link "AX88772C Datasheet Version 1.42", but the file is the
  20-page Product Introduction rev 1.13 (no register map). It does not
  contain the register or frame-format detail. The real datasheet was not
  found; it may be behind a request form. Pages for AX88772/772A/772B
  returned empty bodies.
