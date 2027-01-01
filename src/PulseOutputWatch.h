#pragma once

#include <QByteArray>
#include <QObject>
#include <pulse/pulseaudio.h>
#include <functional>
#include <utility>

// Qt 6.8 removes non-default sinks from its PulseAudio map without
// invalidating the public device list. Watch only the pinned output.
// Native callbacks run on the PulseAudio loop and never touch Player.
class PulseOutputWatch final : public QObject
{
public:
    PulseOutputWatch(QByteArray id, std::function<void()> removed)
        : m_id(std::move(id)), m_removed(std::move(removed))
    {
        if (!m_loop) return;
        m_context = pa_context_new(pa_threaded_mainloop_get_api(m_loop), "Music Player output");
        if (!m_context) return;
        pa_context_set_state_callback(m_context, [](pa_context *context, void *data) {
            if (pa_context_get_state(context) == PA_CONTEXT_READY)
                static_cast<PulseOutputWatch *>(data)->subscribe();
        }, this);
        if (pa_context_connect(m_context, nullptr, PA_CONTEXT_NOAUTOSPAWN, nullptr) == 0)
            m_started = pa_threaded_mainloop_start(m_loop) == 0;
    }

    ~PulseOutputWatch() override
    {
        if (m_started) pa_threaded_mainloop_stop(m_loop);
        if (m_context) {
            pa_context_disconnect(m_context);
            pa_context_unref(m_context);
        }
        if (m_loop) pa_threaded_mainloop_free(m_loop);
    }

private:
    void subscribe()
    {
        pa_context_set_subscribe_callback(m_context, sinkEvent, this);
        if (auto *op = pa_context_subscribe(m_context, PA_SUBSCRIPTION_MASK_SINK, nullptr, nullptr))
            pa_operation_unref(op);
        // Subscribe before resolving the ID so a concurrent unplug is visible.
        if (auto *op = pa_context_get_sink_info_by_name(m_context, m_id.constData(), sinkInfo, this))
            pa_operation_unref(op);
    }

    static void sinkEvent(pa_context *, pa_subscription_event_type_t type, uint32_t index, void *data)
    {
        auto *watch = static_cast<PulseOutputWatch *>(data);
        if ((type & PA_SUBSCRIPTION_EVENT_TYPE_MASK) == PA_SUBSCRIPTION_EVENT_REMOVE &&
            index == watch->m_index)
            watch->notifyRemoval();
    }

    static void sinkInfo(pa_context *context, const pa_sink_info *info, int end, void *data)
    {
        auto *watch = static_cast<PulseOutputWatch *>(data);
        if (info) watch->m_index = info->index;
        if (end < 0 && pa_context_errno(context) == PA_ERR_NOENTITY)
            watch->notifyRemoval();
    }

    void notifyRemoval() { QMetaObject::invokeMethod(this, m_removed, Qt::QueuedConnection); }

    const QByteArray m_id;
    const std::function<void()> m_removed;
    pa_threaded_mainloop *m_loop = pa_threaded_mainloop_new();
    pa_context *m_context = nullptr;
    uint32_t m_index = PA_INVALID_INDEX;
    bool m_started = false;
};
