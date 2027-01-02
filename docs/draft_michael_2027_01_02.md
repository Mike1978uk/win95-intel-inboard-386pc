# Reply to Michael Dale on PR #4 ([posted 2027-01-02](https://github.com/michaeldale/V9x-Remote-Agent/pull/4#issuecomment-8310303248))

```
Hi Michael,

Thank you for merging it, and for finding both of those. I built the branch with your two changes and ran it here.

1. Speed on the 5160: the same as before. A full 800x600 screenshot in 16-bit colour takes 4.2 seconds, against 4.1 to 4.2 with the build I had on it until today (my first version, on 0.19.0). The first two are slower, about 6 to 7.5 seconds, with either.

2. 256 colours: right. I tested this in 86Box on Windows 95 with our Mach8 driver, which does have a 256-colour mode. A full screenshot by strips is identical to the old method, 0 pixels different. The 5160 itself runs in 16-bit colour, so I have not tried 256 colours there.

Both of those were on Windows 95, so you can count that as tested for 16-bit and 256 colours. I have not tried 32-bit, NT, 2000 or the relay.

Thank you again for the care you put into it, and for the agent itself. I use it every day.

Mike
```
