#include "waylandvsyncsource.h"

#include <SDL_syswm.h>

#ifndef SDL_VIDEO_DRIVER_WAYLAND
#warning Unable to use WaylandVsyncSource without SDL support
#else

const struct wl_callback_listener WaylandVsyncSource::s_FrameListener = {
    .done = WaylandVsyncSource::frameDone,
};

WaylandVsyncSource::WaylandVsyncSource(Pacer* pacer)
    : m_Pacer(pacer),
      m_Display(nullptr),
      m_Surface(nullptr),
      m_Callback(nullptr),
      m_CommitPending(false),
      m_Commits(0),
      m_DeferredCommits(0)
{

}

WaylandVsyncSource::~WaylandVsyncSource()
{
    SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION,
                "Wayland vsync source: %d of %d frame callback commits were made after the render lock came free",
                m_DeferredCommits.load(), m_Commits.load());

    if (m_Callback != nullptr) {
        wl_callback_destroy(m_Callback);
        wl_display_roundtrip(m_Display);
    }
}

bool WaylandVsyncSource::initialize(SDL_Window* window, int)
{
    SDL_SysWMinfo info;

    SDL_VERSION(&info.version);

    if (!SDL_GetWindowWMInfo(window, &info)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "SDL_GetWindowWMInfo() failed: %s",
                     SDL_GetError());
        return false;
    }

    // Pacer should not create us for non-Wayland windows
    SDL_assert(info.subsystem == SDL_SYSWM_WAYLAND);

    m_Display = info.info.wl.display;
    m_Surface = info.info.wl.surface;

    // Enqueue our first frame callback
    m_Callback = wl_surface_frame(m_Surface);
    wl_callback_add_listener(m_Callback, &s_FrameListener, this);
    m_CommitPending = true;
    commitIfPending();
    wl_display_flush(m_Display);

    return true;
}

bool WaylandVsyncSource::isAsync()
{
    // Wayland frame callbacks are asynchronous
    return true;
}

void WaylandVsyncSource::frameDone(void* data, struct wl_callback* oldCb, uint32_t)
{
    auto me = (WaylandVsyncSource*)data;

    // Free this callback
    SDL_assert(oldCb == me->m_Callback);
    wl_callback_destroy(oldCb);

    // Wake the Pacer Vsync thread
    me->m_Pacer->signalVsync();

    // Register for another callback
    me->m_Callback = wl_surface_frame(me->m_Surface);
    wl_callback_add_listener(me->m_Callback, &s_FrameListener, data);
    me->m_CommitPending = true;
    me->commitIfPending();
    wl_display_flush(me->m_Display);
}

// The frame callback request only takes effect when m_Surface is committed,
// but m_Surface is the renderer's surface too. A Vulkan driver presenting on
// the rendering thread sets explicit-sync points, attaches its buffer and
// commits, and a commit from this thread landing in the middle of that
// commits the sync points without the buffer. The compositor then kills the
// client (wp_linux_drm_syncobj_surface_v1 error 3, "Missing buffer"). So we
// commit only while holding the renderer's render lock, which renderFrame(),
// setHdrMode() and notifyWindowChanged() hold. When it's taken, the request
// stays pending, and each of those paths calls renderLockReleased() (through
// Pacer::notifyRenderLockReleased()) once it releases the lock.
//
// Returns whether this call made the commit.
bool WaylandVsyncSource::commitIfPending()
{
    if (!m_Pacer->tryAcquireRenderLock()) {
        return false;
    }

    const bool pending = m_CommitPending.exchange(false);
    if (pending) {
        wl_surface_commit(m_Surface);
        m_Commits++;
    }

    m_Pacer->releaseRenderLock();
    return pending;
}

void WaylandVsyncSource::renderLockReleased()
{
    // The requester sets m_CommitPending before it tries the lock, so a
    // request that found the lock taken by whoever just released it is seen here
    if (m_CommitPending && commitIfPending()) {
        m_DeferredCommits++;
        wl_display_flush(m_Display);
    }
}

#endif
