# Identixia FaceSDK for Node.js

```bash
npm install @identixia/facesdk-native
```

```js
const { load } = require("@identixia/facesdk-native");
const sdk = load({ sdkRoot: "/path/to/identixia-facesdk" });
```

## Models, license, and grant

This package does not contain models. Download the edition you licensed:

```
https://downloads.identixia.com/facesdk/2.0.1/models/
```

Ship `catalog.ixm`, the model files, `license.txt`, and `grant.json` with the app or server.
A license key is required to open the models.
