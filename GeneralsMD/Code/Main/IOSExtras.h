#pragma once
#include <TargetConditionals.h>
#include <SDL3/SDL.h>
#if TARGET_OS_IOS
#include <dlfcn.h>

// Play sound even when Silent Mode is on
static void IOSExtras_Audio() {
  dlopen("/System/Library/Frameworks/AVFoundation.framework/AVFoundation", RTLD_NOW);
  void *getClass = dlsym(RTLD_DEFAULT, "objc_getClass");
  void *selName = dlsym(RTLD_DEFAULT, "sel_registerName");
  void *send = dlsym(RTLD_DEFAULT, "objc_msgSend");
  void *makeString = dlsym(RTLD_DEFAULT, "CFStringCreateWithCString");
  if (!getClass || !selName || !send || !makeString) return;
  auto cls = ((void *(*)(const char *))getClass)("AVAudioSession");
  if (!cls) return;
  auto sel = (void *(*)(const char *))selName;
  void *session = ((void *(*)(void *, void *))send)(cls, sel("sharedInstance"));
  const void *category = ((const void *(*)(const void *, const char *, unsigned int))makeString)(
      nullptr, "AVAudioSessionCategoryPlayback", 0x08000100);
  ((bool (*)(void *, void *, const void *, void *))send)(session, sel("setCategory:error:"), category, nullptr);
}

// Three fingers send Esc
static bool SDLCALL IOSExtras_Watch(void *, SDL_Event *e) {
  if (e->type != SDL_EVENT_FINGER_DOWN) return true;
  static bool audioSet = false;
  if (!audioSet) { IOSExtras_Audio(); audioSet = true; }
  const SDL_TouchFingerEvent &f = e->tfinger;
  SDL_Window *win = SDL_GetWindowFromID(f.windowID);
  if (win) {
    int w = 0, h = 0;
    SDL_GetWindowSize(win, &w, &h);
    const float textBottom = 0.70f;  // raise toward 0.90 to slide higher
    SDL_Rect area = { 0, (int)(h * textBottom) - 20, w, 20 };
    SDL_SetTextInputArea(win, &area, 0);
  }
  int count = 0;
  SDL_Finger **fingers = SDL_GetTouchFingers(f.touchID, &count);
  SDL_free(fingers);
  if (count == 3) {
    SDL_Event k;
    SDL_zero(k);
    k.key.windowID = f.windowID;
    k.key.scancode = SDL_SCANCODE_ESCAPE;
    k.key.key = SDLK_ESCAPE;
    k.type = SDL_EVENT_KEY_DOWN; k.key.down = true; SDL_PushEvent(&k);
    k.type = SDL_EVENT_KEY_UP; k.key.down = false; SDL_PushEvent(&k);
  }
  return true;
}
static void IOSExtras_Install() { IOSExtras_Audio(); SDL_AddEventWatch(IOSExtras_Watch, nullptr); }
#else
static void IOSExtras_Install() {}
#endif
