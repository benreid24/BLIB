#ifndef BLIB_SIGNALS_LISTENER_HPP
#define BLIB_SIGNALS_LISTENER_HPP

#include <BLIB/Logging.hpp>
#include <BLIB/Signals/Channel.hpp>
#include <BLIB/Signals/Handler.hpp>
#include <BLIB/Util/NonCopyable.hpp>
#include <tuple>

namespace bl
{
namespace sig
{
class Channel;

namespace detail
{
// template<typename TSignal, typename... TSignalsFilter>
}

/**
 * @brief Base class for signal listeners. Create classes that derive from this to process signals
 *
 * @tparam ...TSignals The types of signals to process
 * @ingroup Signals
 */
template<typename... TSignals>
class Listener : public virtual Handler<TSignals>... {
public:
    /**
     * @brief Initializes the listener
     */
    Listener();

    /**
     * @brief Unsubscribes from the connected channel and destroys the listener
     */
    virtual ~Listener();

    /**
     * @brief Subscribes to the given channel. Use subscribeDeferred if calling from a signal handler
     *
     * @param channel The channel to subscribe to
     */
    void subscribe(Channel& channel);

    /**
     * @brief Subscribes to a subset of the possible signals to the given channel. Useful for when a listener gets
     *        different signals from different channels
     *
     * @tparam ...TSignalsFilter The set of signals to subscribe
     * @param channel The channel to subscribe to
     */
    template<typename... TSignalsFilter>
    void subscribeOnly(Channel& channel);

    /**
     * @brief Subscribes all signals excluding the filtered ones. Useful for when a listener gets different signals from
     *        different channels
     *
     * @tparam ...TSignalsFilter The set of signals to not subscribe
     * @param channel The channel to subscribe to
     */
    template<typename... TSignalsFilter>
    void subscribeExcluding(Channel& channel);

    /**
     * @brief Defers subscription to the given channel. Use this if calling from a signal handler
     *
     * @param channel The channel to subscribe to. Will be synced at the start of the next frame
     */
    void subscribeDeferred(Channel& channel);

    /**
     * @brief Subscribes to a subset of the possible signals to the given channel. Useful for when a listener gets
     *        different signals from different channels
     *
     * @tparam ...TSignalsFilter The set of signals to subscribe
     * @param channel The channel to subscribe to
     */
    template<typename... TSignalsFilter>
    void subscribeOnlyDeferred(Channel& channel);

    /**
     * @brief Subscribes all signals excluding the filtered ones. Useful for when a listener gets different signals from
     *        different channels
     *
     * @tparam ...TSignalsFilter The set of signals to not subscribe
     * @param channel The channel to subscribe to
     */
    template<typename... TSignalsFilter>
    void subscribeExcludingDeferred(Channel& channel);

    /**
     * @brief Unsubscribes from the connected channel
     */
    void unsubscribe();

    /**
     * @brief Unsubscribes from the connected channel but defers the unsubscribe until the start of
     *        the next frame. Use this if calling from a signal handler
     */
    void unsubscribeDeferred();

    /**
     * @brief Returns whether the listener is currently subscribed to a channel for any signal
     */
    bool isSubscribed() const;

    /**
     * @brief Returns whether the listener is full subscribed. False if any signals are not subscribed
     */
    bool isAllSubscribed() const;
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

template<typename... TSignals>
Listener<TSignals...>::Listener() {}

template<typename... TSignals>
Listener<TSignals...>::~Listener() {
    unsubscribe();
}

template<typename... TSignals>
void Listener<TSignals...>::subscribe(Channel& channel) {
    if (channel.isShutdown()) {
        BL_LOG_ERROR << "Cannot subscribe to a shutdown channel";
        return;
    }

    (channel.getStream<TSignals>()->subscribe(static_cast<Handler<TSignals>*>(this)), ...);
}

template<typename... TSignals>
template<typename... TSignalsFilter>
void Listener<TSignals...>::subscribeOnly(Channel& channel) {
    if (channel.isShutdown()) {
        BL_LOG_ERROR << "Cannot subscribe to a shutdown channel";
        return;
    }

    (channel.getStream<TSignalsFilter>()->subscribe(static_cast<Handler<TSignalsFilter>*>(this)), ...);
}

template<typename... TSignals>
template<typename... TSignalsFilter>
void Listener<TSignals...>::subscribeExcluding(Channel& channel) {
    if (channel.isShutdown()) {
        BL_LOG_ERROR << "Cannot subscribe to a shutdown channel";
        return;
    }

    const auto handle = [&channel](auto* handler) {
        using TSignal = typename std::remove_pointer_t<decltype(handler)>::TSignal;
        if constexpr (!((std::is_same_v<TSignal, TSignalsFilter> || ...))) {
            channel.getStream<TSignal>()->subscribe(handler);
        }
    };

    (handle(static_cast<Handler<TSignals>*>(this)), ...);
}

template<typename... TSignals>
void Listener<TSignals...>::subscribeDeferred(Channel& channel) {
    if (channel.isShutdown()) {
        BL_LOG_ERROR << "Cannot subscribe to a shutdown channel";
        return;
    }

    (channel.getStream<TSignals>()->subscribeDeferred(static_cast<Handler<TSignals>*>(this)), ...);
}

template<typename... TSignals>
template<typename... TSignalsFilter>
void Listener<TSignals...>::subscribeOnlyDeferred(Channel& channel) {
    if (channel.isShutdown()) {
        BL_LOG_ERROR << "Cannot subscribe to a shutdown channel";
        return;
    }

    (channel.getStream<TSignalsFilter>()->subscribeDeferred(static_cast<Handler<TSignalsFilter>*>(this)), ...);
}

template<typename... TSignals>
template<typename... TSignalsFilter>
void Listener<TSignals...>::subscribeExcludingDeferred(Channel& channel) {
    if (channel.isShutdown()) {
        BL_LOG_ERROR << "Cannot subscribe to a shutdown channel";
        return;
    }

    const auto handle = [&channel](auto* handler) {
        using TSignal = typename std::remove_pointer_t<decltype(handler)>::TSignal;
        if constexpr (!((std::is_same_v<TSignal, TSignalsFilter> || ...))) {
            channel.getStream<TSignal>()->subscribeDeferred(handler);
        }
    };

    (handle(static_cast<Handler<TSignals>*>(this)), ...);
}

template<typename... TSignals>
void Listener<TSignals...>::unsubscribe() {
    (static_cast<Handler<TSignals>*>(this)->unsubscribe(), ...);
}

template<typename... TSignals>
void Listener<TSignals...>::unsubscribeDeferred() {
    (static_cast<Handler<TSignals>*>(this)->unsubscribeDeferred(), ...);
}

template<typename... TSignals>
bool Listener<TSignals...>::isSubscribed() const {
    return ((static_cast<const Handler<TSignals>*>(this)->subscribedTo != nullptr) || ...);
}

template<typename... TSignals>
bool Listener<TSignals...>::isAllSubscribed() const {
    return ((static_cast<const Handler<TSignals>*>(this)->subscribedTo != nullptr) && ...);
}

} // namespace sig
} // namespace bl

#endif
