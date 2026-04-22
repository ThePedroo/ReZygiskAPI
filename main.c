#include <android/log.h>
#include <unistd.h>

#include "rz_api.h"

#define LOG_TAG "ReZygiskExampleModule"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, LOG_TAG, __VA_ARGS__)
#define LOGV(...) __android_log_print(ANDROID_LOG_VERBOSE, LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

void on_initialize(struct rz_api api) {
  (void) api;

  LOGD("on_initialize called");
}

void on_pre_specialize(struct rz_api api, struct process_specialize_args args, bool is_system_server) {
  (void) api; (void) args;

  LOGD("on_pre_specialize called for %s", is_system_server ? "system server" : "app process");
}

void on_post_specialize(struct rz_api api, struct process_specialize_args args, bool is_system_server) {
  (void) api; (void) args;

  LOGD("on_post_specialize called for %s", is_system_server ? "system server" : "app process");
}

void on_companion_request(int fd) {
  LOGD("Received companion request with fd: %d", fd);

  /* INFO: ALWAYS close the fd when done. */
  close(fd);
}

struct module_information module_information = {
  .version = 1,
  .on_initialize = on_initialize,
  .on_pre_specialize = on_pre_specialize,
  .on_post_specialize = on_post_specialize,
  .on_companion_request = on_companion_request,
  .target_processes = (char *[5]) {
    "netd",
    "adbd",
    "zygote",
    "zygote64",
    NULL
  }
};

