#pragma once
/**
 * @internal
 * @file Internal implementation details for the logger C API
 *
 * This file is not part of the public C API and should not be included
 * by external code.
 */

#include "nix/util/logging.hh"
#include "nix/util/error.hh"
#include "nix_api_logger.h"

#include <memory>
#include <sstream>

namespace nix {

/**
 * @internal
 * Logger implementation that forwards activity events to C function pointers.
 *
 * This allows Rust/C code to observe Nix's build and other activities.
 */
class CallbackLogger : public Logger
{
private:
    nix_activity_start_cb on_start;
    nix_activity_stop_cb on_stop;
    nix_activity_result_cb on_result;
    nix_log_cb on_log;
    void * user_data;
    nix_eval_effect_cb on_eval_effect = nullptr;
    void * eval_effect_user_data = nullptr;

    /**
     * Convert ActivityType enum to string for callbacks
     */
    static const char * activityTypeToString(ActivityType type);

    /**
     * Convert ResultType enum to string for callbacks
     */
    static const char * resultTypeToString(ResultType type);

public:
    /**
     * Create a logger with callbacks
     */
    CallbackLogger(
        nix_activity_start_cb on_start = nullptr,
        nix_activity_stop_cb on_stop = nullptr,
        nix_activity_result_cb on_result = nullptr,
        nix_log_cb on_log = nullptr,
        void * user_data = nullptr);

    ~CallbackLogger() override = default;

    void startActivity(
        ActivityId act,
        Verbosity lvl,
        ActivityType type,
        const std::string & s,
        std::span<const Field> fields,
        ActivityId parent) noexcept override;

    void stopActivity(ActivityId act) noexcept override;

    void result(ActivityId act, ResultType type, std::span<const Field> fields) noexcept override;

    void setEvalEffectCallback(nix_eval_effect_cb callback, void * callbackUserData)
    {
        on_eval_effect = callback;
        eval_effect_user_data = callbackUserData;
    }

    void evalEffect(
        std::string_view kind, std::string_view subject, std::optional<std::string_view> detail) noexcept override;

    void log(Verbosity lvl, std::string_view s) noexcept override
    {
        if (on_log) {
            try {
                std::string msg(s);
                on_log(static_cast<int>(lvl), msg.c_str(), user_data);
            } catch (...) {
                // Silently ignore callback errors
            }
        }
    }

    void logEI(const ErrorInfo & ei) noexcept override
    {
        if (on_log) {
            try {
                std::ostringstream oss;
                showErrorInfo(oss, ei, loggerSettings.showTrace.get());
                log(ei.level, oss.view());
            } catch (...) {
                // Silently ignore callback errors
            }
        }
    }

    void logActivityError(ActivityId act, const ErrorInfo & ei) noexcept override
    {
        logEI(ei);
    }
};

} // namespace nix
