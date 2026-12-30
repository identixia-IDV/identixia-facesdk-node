# Identixia FaceSDK for Node.js

Native Node.js SDK for face recognition, liveness detection, and biometric verification in server and desktop apps.

<!-- identixia-sample-links -->
See the [Identixia Face SDK sample apps](https://github.com/identixia-IDV/identixia-face-samples) for platform examples and [release downloads](https://github.com/identixia-IDV/identixia-face-samples/releases).

```bash
npm install @identixia/facesdk-native@2.0.4
```

```js
const { load } = require("@identixia/facesdk-native");
const sdk = load({ sdkRoot: "/path/to/identixia-facesdk" });
```

The package includes native addons for Windows x64, Linux x86_64, and macOS arm64. Point `sdkRoot`, or the `IDENTIXIA_SDK_ROOT` environment variable, at the SDK folder that contains `lib/<platform>/`. `LD_LIBRARY_PATH` is not needed.

## Models, license, and grant

This package does not contain models. Download the edition you licensed:

```
https://downloads.identixia.com/facesdk/2.0.4/models/
```

Ship `catalog.ixm`, the model files, `license.txt`, and `grant.json` with the app or server.
A license key is required to open the models.
