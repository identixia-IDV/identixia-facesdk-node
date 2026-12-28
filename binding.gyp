{
  "targets": [
    {
      "target_name": "facesdk_native",
      "sources": [ "binding.cc" ],
      "include_dirs": [ "." ],
      "conditions": [
        ["OS=='win'", {
          "libraries": [ "<(module_root_dir)/../../native-link/windows-x64/identixia_face.lib" ],
          "msvs_settings": {
            "VCCLCompilerTool": { "ExceptionHandling": 1 }
          }
        }],
        ["OS=='linux'", {
          "libraries": [
            "-L<(module_root_dir)/../../native-link/linux-x86_64",
            "-lidentixia_face"
          ],
          "ldflags": [
            "-Wl,-rpath,'$$ORIGIN'"
          ]
        }],
        ["OS=='mac'", {
          "libraries": [ "-undefined dynamic_lookup" ]
        }]
      ]
    }
  ]
}
