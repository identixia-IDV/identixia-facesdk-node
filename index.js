"use strict";

const fs = require("fs");
const path = require("path");

function hostFolder() {
  if (process.platform === "darwin") return process.arch === "arm64" ? "macos-arm64" : "macos-x86_64";
  if (process.platform === "linux") return process.arch === "arm64" ? "linux-aarch64" : "linux-x86_64";
  if (process.platform === "win32") return process.arch === "arm64" ? "windows-arm64" : "windows-x64";
  throw new Error("unsupported host");
}

function libraryName() {
  if (process.platform === "darwin") return "libidentixia_face.dylib";
  if (process.platform === "win32") return "identixia_face.dll";
  return "libidentixia_face.so";
}

function load(options) {
  const sdkRoot = (options && options.sdkRoot) || path.resolve(__dirname, "..", "..");
  const folder = hostFolder();
  const library = (options && options.library) || path.join(sdkRoot, "lib", folder, libraryName());
  if (!fs.existsSync(library)) throw new Error("library is missing: " + library);
  const deps = path.join(sdkRoot, "deps", folder);
  const search = [deps, path.dirname(library)].filter((item) => fs.existsSync(item)).join(path.delimiter);
  process.env.PATH = search + path.delimiter + (process.env.PATH || "");
  if (process.platform !== "win32") {
    process.env.LD_LIBRARY_PATH = search + path.delimiter + (process.env.LD_LIBRARY_PATH || "");
  }
  const addonPath = path.join(__dirname, folder, "facesdk_native.node");
  const addon = require(fs.existsSync(addonPath) ? addonPath : path.join(__dirname, "facesdk_native.node"));
  if ((addon.abiVersion() >>> 16) !== 1) throw new Error("ABI major is not 1");
  return {
    abiVersion: () => addon.abiVersion(),
    open(config) {
      return addon.open(typeof config === "string" ? config : JSON.stringify(config));
    },
    execute(ctx, request, parts) {
      const json = typeof request === "string" ? request : JSON.stringify(request);
      return JSON.parse(addon.execute(ctx, json, parts || {}));
    },
    sessionPush(ctx, request) {
      const json = typeof request === "string" ? request : JSON.stringify(request);
      return JSON.parse(addon.sessionPush(ctx, json));
    },
    sessionPoll(ctx, request) {
      const json = typeof request === "string" ? request : JSON.stringify(request);
      return JSON.parse(addon.sessionPoll(ctx, json));
    },
    activate(license) {
      if (addon.activate(license) !== 0) throw new Error("license was not accepted");
    },
    close(ctx) { addon.close(ctx); },
    library,
  };
}

module.exports = { load };
