#include "uwp_util.h"

#include <unknwn.h>
#include <gamingdeviceinformation.h>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.Graphics.Display.h>

using namespace winrt;
using namespace winrt::Windows::ApplicationModel::Core;
using namespace winrt::Windows::UI::Core;
using namespace winrt::Windows::Graphics::Display;

static CoreWindow uwp_get_corewindow()
{
   CoreWindow window = CoreWindow::GetForCurrentThread();
   if (!window)
      window = CoreApplication::MainView().CoreWindow();

   return window;
}

/* The application's view has the window. */
extern "C" void* uwp_get_window_reference(void)
{
   CoreWindow window = uwp_get_corewindow();
   if (!window)
      return nullptr;

   return winrt::get_abi(window);
}

/* Use the render resolution instead of the HDMI output resolution. */
static bool uwp_get_render_size(int *width, int *height)
{
   GAMING_DEVICE_MODEL_INFORMATION info = {};

   if (FAILED(GetGamingDeviceModelInformation(&info)) ||
       info.vendorId != GAMING_DEVICE_VENDOR_ID_MICROSOFT)
      return false;

   switch (info.deviceId) {
   /* The Series S can output 4K, but not render to a 4K swapchain. */
   case GAMING_DEVICE_DEVICE_ID_XBOX_SERIES_S:
      *width = 2560;
      *height = 1440;
      break;

   case GAMING_DEVICE_DEVICE_ID_XBOX_SERIES_X:
   case GAMING_DEVICE_DEVICE_ID_XBOX_SERIES_X_DEVKIT:
   default:
      *width = 3840;
      *height = 2160;
      break;
   }

   return true;
}

/* DisplayInformation must be queried on the window thread.
 * https://github.com/libretro/RetroArch/issues/13491
 */
static void uwp_get_window_size(const CoreWindow &window, int *width, int *height)
{
   float scale = static_cast<float>(
      DisplayInformation::GetForCurrentView().ResolutionScale()) / 100.0f;
   auto bounds = window.Bounds();

   *width = static_cast<int>(bounds.Width * scale);
   *height = static_cast<int>(bounds.Height * scale);
}

extern "C" void uwp_get_size(int *width, int *height)
{
   if (uwp_get_render_size(width, height))
      return;

   CoreWindow window = CoreWindow::GetForCurrentThread();
   if (window) {
      uwp_get_window_size(window, width, height);
      return;
   }

   /* Query the size on the window thread. */
   CoreApplication::MainView().CoreWindow().Dispatcher().RunAsync(
      CoreDispatcherPriority::Normal,
      [width, height]() {
         uwp_get_window_size(CoreWindow::GetForCurrentThread(), width, height);
      }).get();
}
