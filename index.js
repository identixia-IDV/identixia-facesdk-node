"use strict";

const fs = require("fs");
const os = require("os");
const path = require("path");

const PREBUILT = ["linux-x86_64", "macos-arm64", "windows-x64"];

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

/**
 * Loads a shared library into the process and keeps it there, so the addon finds it by name.
 * The system loader reads LD_LIBRARY_PATH and DYLD_LIBRARY_PATH only when a process starts, so setting them here is too late.
 */
function preload(file) {
  const flags = os.constants.dlopen;
  const keepLoaded = process.platform === "darwin" ? 0x80 : 0x1000; // RTLD_NODELETE
  try {
    process.dlopen({ exports: {} }, file, flags.RTLD_NOW | flags.RTLD_GLOBAL | keepLoaded);
  } catch (error) {
    // A plain library is not a Node addon, so Node reports this after loading it. Anything else is a real failure.
    if (!/did not self-register/i.test(error.message)) return error;
  }
  return null;
}

/** The addon next to links to the SDK libraries, in the layout its run path expects. Used when preloading is not enough. */
function linkedAddon(addonPath, libraries, folder) {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), "identixia-"));
  const home = path.join(root, "addon", "facesdk", folder);
  const lib = path.join(root, "lib", folder);
  fs.mkdirSync(home, { recursive: true });
  fs.mkdirSync(lib, { recursive: true });
  for (const file of libraries) {
    for (const target of [home, lib]) fs.symlinkSync(file, path.join(target, path.basename(file)));
  }
  const copy = path.join(home, path.basename(addonPath));
  fs.copyFileSync(addonPath, copy);
  process.once("exit", () => fs.rmSync(root, { recursive: true, force: true }));
  return copy;
}

function sharedLibraries(folder, skip) {
  if (!fs.existsSync(folder)) return [];
  return fs.readdirSync(folder).filter((name) => name !== skip && /\.(dylib|dll)$|\.so(\.|$)/.test(name)).sort().map((name) => path.join(folder, name));
}

function loadAddon(addonPath, library, deps, folder) {
  if (process.platform === "win32") {
    process.env.PATH = [deps, path.dirname(library), process.env.PATH || ""].join(path.delimiter);
    return require(addonPath);
  }
  const companions = [...sharedLibraries(deps), ...sharedLibraries(path.dirname(library), path.basename(library))];
  const loaded = new Set();
  for (const file of companions) {
    if (loaded.has(path.basename(file))) continue;
    loaded.add(path.basename(file));
    preload(file);
  }
  const problem = preload(library);
  if (problem) throw new Error(`The SDK library could not be loaded: ${library}\n${problem.message}`);
  try {
    return require(addonPath);
  } catch (error) {
    if (error.code !== "ERR_DLOPEN_FAILED") throw error;
    return require(linkedAddon(addonPath, [...companions, library].filter((file, i, all) => all.findIndex((f) => path.basename(f) === path.basename(file)) === i), folder));
  }
}

/**
 * Loads the SDK.
 *
 * - `sdkRoot`: the SDK folder that holds `lib/<platform>/`. Defaults to the IDENTIXIA_SDK_ROOT environment variable.
 * - `library`: the path of the native library itself, instead of `sdkRoot`.
 */
function load(options) {
  const folder = hostFolder();
  const bundled = path.resolve(__dirname, "..", "..");
  const sdkRoot = (options && options.sdkRoot) || process.env.IDENTIXIA_SDK_ROOT || bundled;
  const library = path.resolve((options && options.library) || path.join(sdkRoot, "lib", folder, libraryName()));
  if (!fs.existsSync(library)) {
    throw new Error(`The SDK library is missing: ${library}\nPass load({ sdkRoot }) or set IDENTIXIA_SDK_ROOT to the SDK folder that contains lib/${folder}/.`);
  }
  const addonPath = [path.join(__dirname, folder, "facesdk_native.node"), path.join(__dirname, "facesdk_native.node")].find((file) => fs.existsSync(file));
  if (!addonPath) {
    throw new Error(`This package has no prebuilt addon for ${folder}. Prebuilt: ${PREBUILT.join(", ")}. Build binding.cc for ${folder} from the source repository.`);
  }
  const deps = path.join(path.dirname(library), "..", "..", "deps", folder);
  if (process.platform === "win32") {
    // Windows looks for DLLs in the addon's own folder first.
    for (const file of [...sharedLibraries(deps), ...sharedLibraries(path.dirname(library))]) {
      const target = path.join(path.dirname(addonPath), path.basename(file));
      if (fs.existsSync(target) && fs.statSync(target).size === fs.statSync(file).size) continue;
      try {
        fs.copyFileSync(file, target);
      } catch (error) {
        if (!fs.existsSync(target)) throw error;
      }
    }
  }
  const addon = loadAddon(addonPath, library, deps, folder);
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
