# LMFW v0.1.2

**L**ow-level **M**inimal **F**ramework for **W**indowing (or **L**et **M**e **F**\*\**ing **W**indow, take your pick).

LMFW is a low level, and eventually multi-platform windowing library written in C, with minimal dependencies.

Currently, LMFW only supports Linux with backends for Wayland and XCB. It does not aim to have a broad featureset or platform abstracted interface. LMFW only exposes helpers for managing platform-dependent windows.

At LMFW v1.0.0, it is planned to support all major desktop platforms (Linux, Windows, MacOS) with extensive modular features, still sticking to the design philosophy of keeping the core library as a set of helpers for platform dependent windows, and doing nothing more than managing windows (LMFW does not, and will not handle graphics, audio, or other subsystems. It is not a replacement for SDL).

As of now, I would recommend using [RGFW](https://github.com/ColleagueRiley/RGFW) (Riley's General Framework for Windowing), as it is fairly robust and much leaner than GLFW.
