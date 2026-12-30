#include <node_api.h>

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "identixia_face.h"

namespace {

napi_value fail(napi_env env, const char *message) {
    napi_throw_error(env, nullptr, message);
    return nullptr;
}

std::string text(napi_env env, napi_value value) {
    size_t size = 0;
    napi_get_value_string_utf8(env, value, nullptr, 0, &size);
    std::string out(size, '\0');
    napi_get_value_string_utf8(env, value, out.data(), size + 1, &size);
    return out;
}

struct Call {
    std::string json;
    std::vector<std::string> names;
    std::vector<std::vector<uint8_t>> blobs;
    std::vector<ix_face_part> parts;
    ix_face_request req{};
};

bool fill(napi_env env, napi_value json_value, napi_value parts_value, Call &call) {
    call.json = text(env, json_value);
    if (parts_value) {
        napi_valuetype kind = napi_undefined;
        napi_typeof(env, parts_value, &kind);
        if (kind == napi_object) {
            napi_value names;
            napi_get_property_names(env, parts_value, &names);
            uint32_t count = 0;
            napi_get_array_length(env, names, &count);
            for (uint32_t i = 0; i < count; ++i) {
                napi_value key, item;
                napi_get_element(env, names, i, &key);
                napi_get_property(env, parts_value, key, &item);
                bool typed = false;
                napi_is_typedarray(env, item, &typed);
                if (!typed) continue;
                napi_typedarray_type type;
                size_t length = 0;
                void *data = nullptr;
                napi_value buffer;
                size_t offset = 0;
                napi_get_typedarray_info(env, item, &type, &length, &data, &buffer, &offset);
                call.names.push_back(text(env, key));
                const auto *bytes = static_cast<const uint8_t *>(data);
                call.blobs.emplace_back(bytes, bytes + length);
            }
        }
    }
    call.parts.resize(call.names.size());
    for (size_t i = 0; i < call.names.size(); ++i) {
        call.parts[i].name.ptr = reinterpret_cast<const uint8_t *>(call.names[i].data());
        call.parts[i].name.len = call.names[i].size();
        call.parts[i].data.ptr = call.blobs[i].data();
        call.parts[i].data.len = call.blobs[i].size();
    }
    call.req.struct_size = sizeof(call.req);
    call.req.json.ptr = reinterpret_cast<const uint8_t *>(call.json.data());
    call.req.json.len = call.json.size();
    call.req.parts = call.parts.empty() ? nullptr : call.parts.data();
    call.req.part_count = call.parts.size();
    return true;
}

napi_value read_result(napi_env env, ix_face_result *result) {
    if (!result) return fail(env, "no result");
    ix_face_bytes json = ix_face_result_json(result);
    napi_value out;
    napi_create_string_utf8(env, reinterpret_cast<const char *>(json.ptr), json.len, &out);
    ix_face_result_release(result);
    return out;
}

napi_value AbiVersion(napi_env env, napi_callback_info) {
    napi_value out;
    napi_create_uint32(env, ix_face_abi_version(), &out);
    return out;
}

napi_value Open(napi_env env, napi_callback_info info) {
    size_t argc = 1;
    napi_value argv[1];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 1) return fail(env, "open needs config JSON");
    if ((ix_face_abi_version() >> 16) != 1) return fail(env, "ABI major is not 1");
    Call call;
    fill(env, argv[0], nullptr, call);
    ix_face_ctx *ctx = nullptr;
    ix_face_result *result = nullptr;
    int32_t status = ix_face_create(&call.req, &ctx, &result);
    std::string reason;
    if (result) {
        ix_face_bytes json = ix_face_result_json(result);
        if (json.ptr) reason.assign(reinterpret_cast<const char *>(json.ptr), json.len);
        ix_face_result_release(result);
    }
    if (status != IX_FACE_OK || !ctx) {
        const std::string message = "open failed (status " + std::to_string(status) + ")" + (reason.empty() ? "" : ": " + reason);
        return fail(env, message.c_str());
    }
    napi_value out;
    napi_create_bigint_uint64(env, reinterpret_cast<uint64_t>(ctx), &out);
    return out;
}

ix_face_ctx *context(napi_env env, napi_value value) {
    uint64_t handle = 0;
    bool lossless = false;
    napi_get_value_bigint_uint64(env, value, &handle, &lossless);
    return reinterpret_cast<ix_face_ctx *>(handle);
}

napi_value Execute(napi_env env, napi_callback_info info) {
    size_t argc = 3;
    napi_value argv[3];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc < 2) return fail(env, "execute needs a request");
    Call call;
    fill(env, argv[1], argc > 2 ? argv[2] : nullptr, call);
    ix_face_result *result = nullptr;
    ix_face_execute(context(env, argv[0]), &call.req, &result);
    return read_result(env, result);
}

napi_value Session(napi_env env, napi_callback_info info, bool poll) {
    size_t argc = 2;
    napi_value argv[2];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    Call call;
    fill(env, argv[1], nullptr, call);
    ix_face_result *result = nullptr;
    if (poll) ix_face_session_poll(context(env, argv[0]), &call.req, &result);
    else ix_face_session_push(context(env, argv[0]), &call.req, &result);
    return read_result(env, result);
}

napi_value SessionPush(napi_env env, napi_callback_info info) { return Session(env, info, false); }
napi_value SessionPoll(napi_env env, napi_callback_info info) { return Session(env, info, true); }

napi_value Activate(napi_env env, napi_callback_info info) {
    size_t argc = 1;
    napi_value argv[1];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    std::string license = argc ? text(env, argv[0]) : "";
    napi_value out;
    napi_create_int32(env, ix_face_activate(license.c_str()), &out);
    return out;
}

napi_value Close(napi_env env, napi_callback_info info) {
    size_t argc = 1;
    napi_value argv[1];
    napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr);
    if (argc == 1) ix_face_destroy(context(env, argv[0]));
    napi_value out;
    napi_get_undefined(env, &out);
    return out;
}

napi_value Init(napi_env env, napi_value exports) {
    const napi_property_descriptor props[] = {
        {"abiVersion", nullptr, AbiVersion, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"open", nullptr, Open, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"execute", nullptr, Execute, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"sessionPush", nullptr, SessionPush, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"sessionPoll", nullptr, SessionPoll, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"activate", nullptr, Activate, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"close", nullptr, Close, nullptr, nullptr, nullptr, napi_default, nullptr},
    };
    napi_define_properties(env, exports, sizeof(props) / sizeof(props[0]), props);
    return exports;
}

}  // namespace

NAPI_MODULE(NODE_GYP_MODULE_NAME, Init)
