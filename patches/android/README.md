# Android submodule patches

These patches are required on top of the submodule commits pinned by this
repository. They are kept as patches because the fixes live in third-party
repositories where this project has no push access.

## Apply

```sh
git submodule update --init Externals/gli Externals/xrLuaFix
git -C Externals/gli apply ../../patches/android/gli-android-lp64.patch
git -C Externals/xrLuaFix apply ../../patches/android/xrluafix-monolith-logcallback.patch
```

## What they fix

- `gli`: Android/GLES build. Disables the Direct3D includes that do not
  compile with the current GLM and uses `glm::u64`/`glm::i64` for the 64-bit
  format table entries.
- `xrLuaFix`: Monolith's `SetLogCB` takes a plain function pointer, while
  OpenXRay's version takes a callback structure. The patch adapts the Lua
  logger to the Monolith signature.

The `src/3rd party/optick-git` submodule may show local line-ending churn in
its samples; Optick is not part of the Android build, so no patch is provided
for it.
