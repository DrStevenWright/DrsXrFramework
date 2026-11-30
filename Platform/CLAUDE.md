# Platform layer

The framework's boundary with the XR runtime and vendor SDKs. Modules here may depend on Base, Common and engine XR modules (`HeadMountedDisplay`, `XRBase`, `OpenXR`).

**Belongs here:** everything that knows which XR system, runtime or vendor is in use: device and tracking queries, tracking-space setup, runtime selection and vendor-specific code. Today: `DrsXrPlatform`, with the XR arbiter and passthrough (see its CLAUDE.md).

**Doesn't belong here:** gameplay. Components, pawns and per-world services go in `GameSupport/` or `Game/` and call into this layer.

- **No vendor plugin dependencies** (see the root CLAUDE.md). Check for the OpenXR extension instead, with `IsExtensionEnabled` and the system properties, so the code works whoever provides it.
- Keep XR details behind framework APIs, so higher layers stay vendor-neutral.
- Platform code is local-only: it holds no replicated state.
