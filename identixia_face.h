/*
 * Identixia FaceSDK C interface.
 *
 * The same library exports two commercial surfaces:
 *   1. The platform ABI: ix_face_create / ix_face_execute and the result readers.
 *   2. Named function calls, one commercial operation per function.
 *
 * Both surfaces write the ix.face/1 envelope. Named calls take the output
 * buffer and its size. A buffer that is too small returns IX_FACE_ERR_BUFFER
 * and leaves the buffer unchanged.
 */
#ifndef IDENTIXIA_FACE_H
#define IDENTIXIA_FACE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && defined(IX_FACE_BUILD)
#define IX_FACE_API __declspec(dllexport)
#elif defined(_WIN32)
#define IX_FACE_API __declspec(dllimport)
#else
#define IX_FACE_API __attribute__((visibility("default")))
#endif

enum {
    IX_FACE_OK = 0,
    IX_FACE_ERR_ARGUMENT = -1,
    IX_FACE_ERR_BUFFER = -2,
    IX_FACE_ERR_NOT_OPEN = -3,
    IX_FACE_ERR_NOT_LICENSED = -4,
    IX_FACE_ERR_MODEL = -5,
    IX_FACE_ERR_INFERENCE = -6,
    IX_FACE_ERR_LICENSE = -7,
    IX_FACE_ERR_UNSUPPORTED = -8
};

typedef struct { const uint8_t *ptr; size_t len; } ix_face_bytes;
typedef struct { ix_face_bytes name, data; } ix_face_part;
typedef struct {
    uint32_t struct_size;
    ix_face_bytes json;
    const ix_face_part *parts;
    size_t part_count;
} ix_face_request;

typedef struct ix_face_ctx ix_face_ctx;
typedef struct ix_face_result ix_face_result;

/* Packed RGB, 3 bytes per pixel. stride is bytes per row, at least width * 3. */
typedef struct {
    const uint8_t *rgb;
    int width;
    int height;
    int stride;
} ix_face_image;

IX_FACE_API uint32_t ix_face_abi_version(void);

/* Platform ABI. config JSON names pipeline, modelRoot, licenseRef, threads, device. */
IX_FACE_API int32_t ix_face_create(const ix_face_request *config, ix_face_ctx **ctx, ix_face_result **out);
IX_FACE_API int32_t ix_face_execute(ix_face_ctx *ctx, const ix_face_request *req, ix_face_result **out);
IX_FACE_API int32_t ix_face_session_push(ix_face_ctx *ctx, const ix_face_request *req, ix_face_result **out);
IX_FACE_API int32_t ix_face_session_poll(ix_face_ctx *ctx, const ix_face_request *req, ix_face_result **out);
IX_FACE_API ix_face_bytes ix_face_result_json(const ix_face_result *out);
IX_FACE_API size_t ix_face_result_part_count(const ix_face_result *out);
IX_FACE_API int32_t ix_face_result_part(const ix_face_result *out, size_t index, ix_face_part *part);
IX_FACE_API void ix_face_result_release(ix_face_result *out);
IX_FACE_API void ix_face_destroy(ix_face_ctx *ctx);

/*
 * Named function library. model_dir is the sealed models directory.
 * grant_path is the license grant file. NULL looks for grant.json beside model_dir.
 * family is "server", "mobile", or a server pipeline id such as "face.identity.method1.v1".
 * A pipeline id runs that product's methods. "server" runs face.analyze.v1 and face.identity.method3.v1.
 */
IX_FACE_API int ix_face_open(const char *model_dir, const char *grant_path, const char *family);
IX_FACE_API int ix_face_close(void);
IX_FACE_API int ix_face_activate(const char *license);
IX_FACE_API int ix_face_machine_code(char *out, size_t out_size);
IX_FACE_API int ix_face_license_status(char *out, size_t out_size);

IX_FACE_API int ix_face_detect(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_landmarks(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_attributes(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_age(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_quality(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_pose(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_crop(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_analyze(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_template(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_compare(const ix_face_image *probe, const ix_face_image *reference, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_verify(const ix_face_image *probe, const ix_face_image *reference, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_search(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_identify(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_liveness(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_deepfake(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_liveness_frames(const ix_face_image *frames, int frame_count, const char *options_json, char *out, size_t out_size);

IX_FACE_API int ix_face_gallery_create(const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_gallery_enroll(const ix_face_image *image, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_gallery_list(const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_gallery_remove(const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_gallery_delete(const char *options_json, char *out, size_t out_size);

IX_FACE_API int ix_face_start_session(const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_submit_frame(const ix_face_image *frame, const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_read_events(const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_best_shot(const char *options_json, uint8_t *rgb, size_t capacity, int *width, int *height);
IX_FACE_API int ix_face_finish_session(const char *options_json, char *out, size_t out_size);
IX_FACE_API int ix_face_cancel_session(const char *options_json, char *out, size_t out_size);

IX_FACE_API int ix_face_run_workflow(const ix_face_image *selfie, const ix_face_image *portrait, const char *options_json, char *out, size_t out_size);

#ifdef __cplusplus
}
#endif

#endif
