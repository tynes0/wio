#pragma once

#include <dtlog.h>

#include <vector>

#include "general/core.h"
#include "utility.h"

namespace wio
{
    // Compiler progress/diagnostics must not contaminate source dumps or program
    // stdout. Color is applied by the CLI presentation layer, not this sink.
    class DiagnosticSink final : public dtlog::isink
    {
    public:
        void log(const std::string& message, dtlog::log_level level) override;
    };

    using DiagnosticLogger = dtlog::logger<DiagnosticSink>;

    enum class DiagnosticSeverity : unsigned char
    {
        Warning,
        Error
    };

    struct DiagnosticRecord
    {
        DiagnosticSeverity severity;
        std::string message;
    };

    // NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
    class Logger
    {
    public:
        explicit Logger(bool emitMessages = true);

        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;
        
        static Logger& get();
        DiagnosticLogger& getLogger();

        template <class ...Args>
        void addWarning(const std::string& message, Args&&... args)
        {
            if (areTheWarningsBeingTreatedAsErrors())
            {
                addError(message, std::forward<Args>(args)...);
            }
            else if (!diagnosticProbeErrorCounts_.empty())
            {
                return;
            }
            else
            {
                diagnostics_.push_back({DiagnosticSeverity::Warning, common::formatString(message, args...)});
                if (emitMessages_)
                    logger_.warning(message, std::forward<Args>(args)...);
                warningCount_++;
            }
        }

        template <class ...Args>
        void addError(const std::string& message, Args&&... args)
        {
            if (!diagnosticProbeErrorCounts_.empty())
            {
                diagnosticProbeErrorCounts_.back()++;
                return;
            }

            diagnostics_.push_back({DiagnosticSeverity::Error, common::formatString(message, args...)});
            if (emitMessages_)
                logger_.error(message, std::forward<Args>(args)...);
            errorCount_++;
        }

        template <class ExceptionClass>
        void processTheErrors() 
        {
            if (errorCount_ > 0)
            {
                int errCount = errorCount_;
                errorCount_ = 0;
                throw ExceptionClass((std::to_string(errCount) + " error(s) found during compilation.").c_str());
            }
        }

        void processTheWarnings();

        void beginDiagnosticProbe();
        int32_t endDiagnosticProbe();

        int32_t getErrorCount() const  { return errorCount_; }
        int32_t getWarningCount() const { return warningCount_; }
        void setWarningsAsErrors(bool enabled) noexcept
        {
            warningsAsErrors_ = enabled;
        }
        const std::vector<DiagnosticRecord>& diagnostics() const noexcept
        {
            return diagnostics_;
        }

    private:
        friend class DiagnosticScope;
        static Logger* exchangeCurrent(Logger* next) noexcept;
        bool areTheWarningsBeingTreatedAsErrors() const noexcept;

        DiagnosticLogger logger_;
        int32_t warningCount_;
        int32_t errorCount_;
        std::vector<int32_t> diagnosticProbeErrorCounts_;
        std::vector<DiagnosticRecord> diagnostics_;
        bool emitMessages_;
        bool warningsAsErrors_ = false;
    };

    class DiagnosticScope final
    {
    public:
        explicit DiagnosticScope(Logger& logger) noexcept;
        ~DiagnosticScope();
        DiagnosticScope(const DiagnosticScope&) = delete;
        DiagnosticScope& operator=(const DiagnosticScope&) = delete;

    private:
        Logger* previous_;
    };
}

#define WIO_LOG_TRACE(...) ::wio::Logger::get().getLogger().trace(__VA_ARGS__)
#define WIO_LOG_INFO(...) ::wio::Logger::get().getLogger().info(__VA_ARGS__)
#define WIO_LOG_DEBUG(...) ::wio::Logger::get().getLogger().debug(__VA_ARGS__)
#define WIO_LOG_WARN(...) ::wio::Logger::get().getLogger().warning(__VA_ARGS__)
#define WIO_LOG_ERROR(...) ::wio::Logger::get().getLogger().error(__VA_ARGS__)
#define WIO_LOG_FATAL(...) ::wio::Logger::get().getLogger().critical(__VA_ARGS__)

#define WIO_RUNTIME_LOG_TRACE(...) ::wio::Logger::get().getLogger().trace(__VA_ARGS__)
#define WIO_RUNTIME_LOG_INFO(...) ::wio::Logger::get().getLogger().info(__VA_ARGS__)
#define WIO_RUNTIME_LOG_DEBUG(...) ::wio::Logger::get().getLogger().debug(__VA_ARGS__)
#define WIO_RUNTIME_LOG_WARN(...) ::wio::Logger::get().getLogger().warning(__VA_ARGS__)
#define WIO_RUNTIME_LOG_ERROR(...) ::wio::Logger::get().getLogger().error(__VA_ARGS__)
#define WIO_RUNTIME_LOG_FATAL(...) ::wio::Logger::get().getLogger().critical(__VA_ARGS__)

#define WIO_LOG_ADD_WARN(loc, ...) ::wio::Logger::get().addWarning("Warning [{}]: {}", (loc).toDiagnosticString(), common::formatString(__VA_ARGS__))
#define WIO_LOG_ADD_ERROR(loc, ...) ::wio::Logger::get().addError("Error [{}]: {}", (loc).toDiagnosticString(), common::formatString(__VA_ARGS__))

#define WIO_LOG_PROCESS_WARNINGS() ::wio::Logger::get().processTheWarnings()
#define WIO_LOG_PROCESS_ERRORS(T) ::wio::Logger::get().processTheErrors<T>()

#ifdef _DEBUG
    #define WIO_ASSERT(condition, ...) do { if(!(condition)) { WIO_LOG_FATAL("Assertion failed. File: {0}, Line: {1}, Message: {2}", __FILE__, __LINE__, __VA_ARGS__); WIO_DEBUGBREAK(); } } while(false)
#else // _DEBUG
    #define WIO_ASSERT() (void)(0)
#endif // _DEBUG

#define WIO_CONDITIONAL_THROW(condition, throwClass, ...) do { if(!(condition)) { throw throwClass(__VA_ARGS__); } } while(false)
