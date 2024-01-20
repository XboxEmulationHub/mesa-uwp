#ifndef UWP_UTIL_H
#define UWP_UTIL_H

#ifdef __cplusplus
extern "C" {
#endif

void* uwp_get_window_reference(void);
void uwp_get_size(int *width, int *height);

#ifdef __cplusplus
}
#endif

#endif
