#ifndef RZ_API_H
#define RZ_API_H

#include <stdint.h>

#include <jni.h>

/* INFO: Things that go outside the core scope of the API, and might not be available. */
/* IMPL INFO: Perhaps provide a get_extension_function function to allow a module to query for a specific extension, as
                providing things this way disallow different Zygisk impls to set new ones -- though they shouldn't. */
struct rz_api_extensions {
  /* INFO: API Extension 1 */

  /*
    INFO: Hook a PLT entry for a symbol in a library. The hook will be applied immediately.

    return:
      - true: the hook was applied successfully. Zygisk accepted.
      - false: Zygisk implementation rejected (e.g. lib not found, or hookable symbol not found

     IMPL INFO: Perhaps we should hold back a bit and wait for PLTI, and see if hook by suffix could be useful too?
  */
  bool (*plt_hook)(const char *lib_name, const char *sym_name, bool by_prefix, void *new_func, void **orig_func);

  /*
    INFO: Hook a JNI method. The hook will be applied immediately.

    return:
      - true: the hook was applied successfully. Zygisk accepted.
      - false: Zygisk implementation rejected (e.g. class/method not found, or unsupported method type)
  */
  /* IMPL INFO: Is it useful? Maybe not, but regardless perhaps it should be kept. */
  // bool (*jni_hook)(const char *class_name, const char *method_name, const char *method_sig, void *new_func, void **orig_func);

  /* IMPL INFO: Maybe add inline hook? It is an extension anyway. It can be NULL. */
  // bool (*inline_hook)(void *target, void *new_func, void **orig_func);
};

enum rz_flags {
  /* Bit 0: Is the process denylisted? */
  FLAG_DENYLISTED = 1 << 0,
  /* Bit 1: Is it the manager process? */
  FLAG_MANAGER_PROCESS = 1 << 1,
  /* Bit 2: Will be fd closing happen or not (Zygote only) */
  FLAG_ZYGOTE_FD_CLOSING = 1 << 2,
  /* Bit 3: Root implemententation used is Magisk */
  FLAG_ROOT_IMPL_MAGISK = 1 << 3,
  /* Bit 4: Root implemententation used is KernelSU */
  FLAG_ROOT_IMPL_KERNELSU = 1 << 4,
  /* Bit 5: Root implemententation used is APatch */
  FLAG_ROOT_IMPL_APATCH = 1 << 5,
};

enum rz_options {
  /* 0: Denylist the process. This will make root mounts be or not umounted. Values: 0, 1 */
  OPTION_DENYLIST_PROCESS = 0,
  /* 1: Unload the module from the process. Values: 0, 1 (Zygote only) */
  OPTION_UNLOAD_MODULE = 1,
};

struct rz_api {
  /* INFO: API Extensions */
  /* IMPL INFO: Pointer so that it doesn't take up additional space if more extensions are added in the future.
                  It can never be NULL. */
  struct rz_api_extensions *extensions;

  /* INFO: API 1 */

  /*
    INFO: Connect to the companion process. This is a UNIX socket connection. file descriptor management is up to the caller if it succeeds.

    return:
      - -1: an error occured (see errno) -- TODO: Maybe we should make an error list? Or is errno sufficient? errno can cause detections if it was something diff
      - >=0: the fd of the socket to the companion process
  */
  /* IMPL INFO: Fast punish module by checking if on_companion_request is set */
  int (*connect_to_companion)(void);

  /*
    IMPL INFO: Could we separate this in other functions? Or use something like get_flag(integer representing what field, such as root impl) instead?
    INFO: Get the flags about the current process and the environment. Such as root implementation used, if it is denylisted, etc.

    return:
      - rz_flags bitmask with the flags. 0 means error or no flags.

    IMPL INFO: bit 0 WILL change if some module sets the denylist option, but the others won't change during the process lifetime. Maybe
                 we could have a separate flag just for that purpose, since it makes it ambiguous.
  */
  enum rz_flags (*get_flags)(void);

  /*
    INFO: Sets the options for the module in the process. Some are available only for Zygote.

    options:
      - 0: Denylist the process. This will make root mounts be or not umounted. Values: 0, 1
      - 1: Unload the module from the process. Values: 0, 1 (Zygote only)

    return:
      - true: the option was set successfully. Zygisk accepted.
      - false: Zygisk implementation rejected (e.g. trying to set an unsupported option)

    IMPL INFO: Perhaps we would find it to be interesting to have more options?
  */
  bool (*set_options)(enum rz_options option, int value);

  /*
    IMPL INFO: Zygote only!!
    INFO: Allows the provided file descriptor to not be closed. Will always return false after preSpecialize.

    return:
      - true: the fd won't be closed. Zygisk accepted.
      - false: Zygisk implementation rejected (e.g. unsupported fd, like an unamed UNIX socket)

    IMPL INFO: Make it reject unsupported fds. Reading Zygote source to find all of them is required.
  */
  bool (*exempt_fd)(int fd);
};



struct app_specialize_args {
  jint *uid;
  jint *gid;
  jintArray *gids;
  jint *runtime_flags;
  jobjectArray *rlimits;
  jint *mount_external;
  jstring *se_info;
  jstring *nice_name;
  jstring *instruction_set;
  jstring *app_data_dir;

  jintArray *const fds_to_ignore;
  jboolean *const is_child_zygote;
  jboolean *const is_top_app;
  jobjectArray *const pkg_data_info_list;
  jobjectArray *const whitelisted_data_info_list;
  jboolean *const mount_data_dirs;
  jboolean *const mount_storage_dirs;

  jboolean *const mount_sysprop_overrides;
};

struct server_specialize_args {
  jint *uid;
  jint *gid;
  jintArray *gids;
  jint *runtime_flags;
  jlong *permitted_capabilities;
  jlong *effective_capabilities;
};

/* INFO: It can be one or another */
/* IMPL INFO: Maybe this will deteriorate compiler optimization opportunities? Maybe we should not care */
struct process_specialize_args {
  union {
    struct app_specialize_args app;
    struct server_specialize_args server;
  };
};

struct module_information {
  /* IMPL INFO: Only current version <= (supplied version) is supported. Otherwise, the module won't be loaded */
  uint32_t version;
  /* IMPL INFO: API will ONLY be available till libzygisk.so is unloaded */
  /* IMPL INFO: Maybe keep structures not as pointers to disallow modules from modifying them. Actually,
                  maybe not for allowing modules to set extensions? No idea. */
  /* IMPL INFO: They can be set to NULL if the module doesn't care about them. */

  /* INFO: On initialize will be called globally, as soon as all modules are loaded. Means: global Zygote, and global process */
  void (*on_initialize)(struct rz_api api);
  void (*on_pre_specialize)(struct rz_api api, struct process_specialize_args args, bool is_system_server);
  void (*on_post_specialize)(struct rz_api api, struct process_specialize_args args, bool is_system_server);
  /* IMPL INFO: Should we close ourselves the fd? */
  void (*on_companion_request)(int fd);

  /* IMPL INFO: E.g.:
     .target_processes = {
       "netd",
       "adbd",
       "zygote",
       "NOT AN APP PROCESS!!!!",
       NULL -- Has to be NULL terminated to indicate the end of the list
     }
  */
  char *target_processes[];
};

__attribute__((visibility("default")))
extern struct module_information module_information;

/* GUIDE INFO: We should keep reminding people to avoid use libraries. To avoid C++, to use -nostartfiles,
                 etc. Link ThePedroo's guide for some info. We also should add some info on what functions
                 are hooked, when ELF functions are called, what to avoid, how to ensure a clean library,
                 etc.
*/

#endif /* RZ_API_H */