#include "AppContext.h"

bool AppContext::isLampProfile() const {
#if defined(SPROUT_PROFILE_DESK_LAMP)
  return true;
#else
  return false;
#endif
}
