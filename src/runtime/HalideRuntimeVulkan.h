#ifndef HALIDE_HALIDERUNTIMEVULKAN_H
#define HALIDE_HALIDERUNTIMEVULKAN_H

// Don't include HalideRuntime.h if the contents of it were already pasted into a generated header above this one
#ifndef HALIDE_HALIDERUNTIME_H

#include "HalideRuntime.h"

#endif
/** \file
 *  Routines specific to the Halide Vulkan runtime.
 */

#ifdef __cplusplus
extern "C" {
#endif

#define HALIDE_RUNTIME_VULKAN

// Guard against redefining handles if vulkan.h was included elsewhere
#ifndef VK_DEFINE_HANDLE

#define HALIDE_VULKAN_DEFINE_HANDLE(object) typedef struct object##_T *(object);

#ifndef HALIDE_VULKAN_USE_64_BIT_PTR_DEFINES
#if defined(__LP64__) || defined(_WIN64) || (defined(__x86_64__) && !defined(__ILP32__)) || defined(_M_X64) || defined(__ia64) || defined(_M_IA64) || defined(__aarch64__) || defined(__powerpc64__) || (defined(__riscv) && __riscv_xlen == 64)
#define HALIDE_VULKAN_USE_64_BIT_PTR_DEFINES 1
#else
#define HALIDE_VULKAN_USE_64_BIT_PTR_DEFINES 0
#endif
#endif

#ifndef HALIDE_VULKAN_DEFINE_NON_DISPATCHABLE_HANDLE
#if (HALIDE_VULKAN_USE_64_BIT_PTR_DEFINES == 1)
#define HALIDE_VULKAN_DEFINE_NON_DISPATCHABLE_HANDLE(object) typedef struct object##_T *(object);
#else
#define HALIDE_VULKAN_DEFINE_NON_DISPATCHABLE_HANDLE(object) typedef uint64_t(object);
#endif
#endif

HALIDE_VULKAN_DEFINE_HANDLE(VkInstance)
HALIDE_VULKAN_DEFINE_HANDLE(VkPhysicalDevice)
HALIDE_VULKAN_DEFINE_HANDLE(VkDevice)
HALIDE_VULKAN_DEFINE_HANDLE(VkQueue)
HALIDE_VULKAN_DEFINE_NON_DISPATCHABLE_HANDLE(VkCommandPool)
HALIDE_VULKAN_DEFINE_NON_DISPATCHABLE_HANDLE(VkDebugUtilsMessengerEXT)

#endif

extern const struct halide_device_interface_t *halide_vulkan_device_interface();

/** These are forward declared here to allow clients to override the
 *  Halide Vulkan runtime. Do not call them. */
// @{
/** Invocation-local storage emitted by the matching compiler. Successful init
 * owns one cache hold until finalize; the storage must live through finalization.
 * Its two pointer fields match the compiler's stack-allocated make_struct. */
struct halide_vulkan_kernel_hold {
    void *allocator;
    void *state;
};
extern int halide_vulkan_initialize_kernels_with_hold(void *user_context, void **state_ptr,
                                                      const char *src, int size,
                                                      struct halide_vulkan_kernel_hold *hold);

extern int halide_vulkan_run(void *user_context,
                             void *state_ptr,
                             const char *entry_name,
                             int blocksX, int blocksY, int blocksZ,
                             int threadsX, int threadsY, int threadsZ,
                             int shared_mem_bytes,
                             size_t arg_sizes[],
                             void *args[],
                             int8_t arg_is_buffer[]);

/** Releases only the captured cache hold; does not acquire a native context,
 * resolve dispatch functions or allocate. Call exactly once after successful init. */
extern void halide_vulkan_finalize_kernel_hold(void *user_context, void *hold);

// @}

// The default implementation of halide_acquire_vulkan_context uses
// the global pointers above, and serializes access with a spin lock.
// Overriding implementations of acquire/release must implement the
// following behavior:

// - halide_acquire_vulkan_context should always store a valid
//   instance/device/queue in the corresponding out parameters,
//   or return an error code.
// - A call to halide_acquire_vulkan_context is followed by a matching
//   call to halide_release_vulkan_context. halide_acquire_vulkan_context
//   should block while a previous call (if any) has not yet been
//   released via halide_release_vulkan_context.
// - Parameters:
//      allocator: an internal halide type handle used for allocating resources
//      instance: the vulkan instance handle
//      device: the vulkan device handle
//      physical_device: the vulkan physical device handle
//      queue: the vulkan queue handle
//      queue_family_index: the index corresponding to the device queue properties for the device (as described by vkGetPhysicalDeviceQueueFamilyProperties)
//      create: if set to true, attempt to create a new vulkan context, otherwise acquire the current one
struct halide_vulkan_memory_allocator;
extern int halide_vulkan_acquire_context(void *user_context,
                                         struct halide_vulkan_memory_allocator **allocator,
                                         VkInstance *instance,
                                         VkDevice *device,
                                         VkPhysicalDevice *physical_device,
                                         VkQueue *queue,
                                         uint32_t *queue_family_index,
                                         VkDebugUtilsMessengerEXT *messenger,
                                         bool create = true);

extern int halide_vulkan_release_context(void *user_context,
                                         VkInstance instance,
                                         VkDevice device,
                                         VkQueue queue,
                                         VkDebugUtilsMessengerEXT messenger);

typedef int (*halide_vulkan_acquire_context_t)(void *,                                    // user_context
                                               struct halide_vulkan_memory_allocator **,  // allocator out parameter
                                               VkInstance *,                              // instance out parameter
                                               VkDevice *,                                // device out parameter
                                               VkPhysicalDevice *,                        // physical device out parameter
                                               VkQueue *,                                 // queue out parameter
                                               uint32_t *,                                // queue family index out parameter
                                               VkDebugUtilsMessengerEXT *,                // debug messenger out parameter
                                               bool);                                     // should create a context if none exist
typedef int (*halide_vulkan_release_context_t)(void *,                                    // user_context
                                               VkInstance,                                // instance
                                               VkDevice,                                  // device
                                               VkQueue,                                   // queue
                                               VkDebugUtilsMessengerEXT);                 // debug messenger

/** Set custom methods to acquire and release Vulkan contexts */
// @{
extern halide_vulkan_acquire_context_t halide_set_vulkan_acquire_context(halide_vulkan_acquire_context_t handler);
extern halide_vulkan_release_context_t halide_set_vulkan_release_context(halide_vulkan_release_context_t handler);
// @}

typedef void *(*halide_vulkan_symbol_resolver_t)(void *user_context, const char *name);

/** Override how the Vulkan loader's entry points are resolved, e.g. to use
 * the embedder's own loader or shim. A null handler restores the default,
 * which loads the Vulkan loader library (HL_VK_LOADER_LIB, then well-known
 * names). Returns the previous handler. */
extern halide_vulkan_symbol_resolver_t halide_set_vulkan_symbol_resolver(halide_vulkan_symbol_resolver_t handler);

/** Ensure a Halide Vulkan memory allocator exists for an externally-managed
 * Vulkan context. Intended for embedders that override
 * halide_vulkan_acquire_context()/halide_vulkan_release_context().
 *
 * The embedder should store the returned allocator with the same object that
 * owns the external context, return it from later acquire-context calls for
 * that context, and release it when that external context is torn down.
 *
 * This call refreshes Halide's Vulkan dispatch tables for the supplied
 * instance/device. If `*allocator` is null, a new allocator bound to
 * `device`/`physical_device` is created and stored back. If `*allocator` is
 * non-null, it must already be bound to the supplied device.
 */
extern int halide_vulkan_acquire_memory_allocator(void *user_context,
                                                  struct halide_vulkan_memory_allocator **allocator,
                                                  VkInstance instance,
                                                  VkDevice device,
                                                  VkPhysicalDevice physical_device);

/** Destroy a Halide Vulkan memory allocator created for an externally-managed
 * Vulkan context after the embedder has ensured no in-flight Halide work is
 * using it. This only releases Halide-owned allocator and shader-module state;
 * it does not destroy the Vulkan instance, device, queue, or any
 * embedder-owned debug messenger.
 *
 * This call refreshes Halide's Vulkan dispatch tables for the supplied
 * instance/device. The supplied device and physical_device must match the
 * allocator's context. Outstanding kernel holds cause an error without consuming
 * the allocator; finish kernel finalization before retrying release. The embedder
 * must serialize new acquisitions against allocator destruction.
 */
extern int halide_vulkan_release_memory_allocator(void *user_context,
                                                  struct halide_vulkan_memory_allocator *allocator,
                                                  VkInstance instance,
                                                  VkDevice device,
                                                  VkPhysicalDevice physical_device);

/** Set the underlying VkBuffer for a halide_buffer_t, starting at an explicit
 * byte offset into it. The VkBuffer remains owned by the caller. The offset
 * must satisfy the device's minStorageBufferOffsetAlignment when the buffer is
 * bound to a kernel. The device field of the halide_buffer_t must be 0 when
 * this routine is called.
 */
extern int halide_vulkan_wrap_vk_buffer_with_offset(void *user_context,
                                                    struct halide_buffer_t *buf,
                                                    uint64_t vk_buffer,
                                                    uint64_t offset);

/** Set the underlying VkBuffer for a halide_buffer_t. Equivalent to
 * halide_vulkan_wrap_vk_buffer_with_offset(..., 0).
 */
extern int halide_vulkan_wrap_vk_buffer(void *user_context,
                                        struct halide_buffer_t *buf,
                                        uint64_t vk_buffer);

/** Disconnect a halide_buffer_t from the VkBuffer it was previously wrapped
 * around. Frees the wrapper metadata but does not destroy the VkBuffer.
 */
extern int halide_vulkan_detach_vk_buffer(void *user_context, struct halide_buffer_t *buf);

/** Return the underlying VkBuffer for a halide_buffer_t. */
extern uintptr_t halide_vulkan_get_vk_buffer(void *user_context, struct halide_buffer_t *buf);

/** Return the byte offset of a wrapped or cropped halide_buffer_t into its
 * underlying VkBuffer.
 */
extern uint64_t halide_vulkan_get_vk_crop_offset(void *user_context, struct halide_buffer_t *buf);
// --

// Override the default allocation callbacks (default uses Vulkan runtime implementation)
extern void halide_vulkan_set_allocation_callbacks(const struct VkAllocationCallbacks *callbacks);

// Access the current allocation callbacks
// -- may return nullptr ... which indicates the default Vulkan runtime implementation is being used)
extern const struct VkAllocationCallbacks *halide_vulkan_get_allocation_callbacks(void *user_context);

// Access methods to assign/retrieve required layer names for the context
extern void halide_vulkan_set_layer_names(const char *n);
extern const char *halide_vulkan_get_layer_names(void *user_context);

// Access methods to assign/retrieve required externsion names for the context
extern void halide_vulkan_set_extension_names(const char *n);
extern const char *halide_vulkan_get_extension_names(void *user_context);

// Access methods to assign/retrieve required device type names for the context (either "cpu", "gpu" (any), "discrete-gpu" (only), "virtual-gpu" (sw))
extern void halide_vulkan_set_device_type(const char *n);
extern const char *halide_vulkan_get_device_type(void *user_context);

// Access methods to assign/retrieve specific build options to the Vulkan runtime compiler
extern void halide_vulkan_set_build_options(const char *n);
extern const char *halide_vulkan_get_build_options(void *user_context);

#ifdef __cplusplus
}  // End extern "C"
#endif

#endif  // HALIDE_HALIDERUNTIMEVULKAN_H
