# besen.js

darf ich?

didjer?

## Vision

React Nitro is a framework to build native mobile apps (iOS + Android) using JS and React.
Here's the tech stack:

- Nitro Modules (forked from https://github.com/margelo/nitro) is the bridge between JS and native (C++, Swift, Kotlin)
- React/JSX is used for rendering
- Hermes is used as a JS engine and exposes APIs via JSI
- Layout Engine is not yet confirmed (perhaps Yoga? C++ or JS?)
- JS bundler should be fast, support hot-module-reloading, emit a single JS file (because Hermes/JSI does not support modules)
- All core libraries (nitro-camera, nitro-video, nitro-image, ...) should be opinioated high-quality enterprise-grade libraries built and maintained by us
