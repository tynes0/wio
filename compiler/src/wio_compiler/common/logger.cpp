#include "wio/common/logger.h"

#include "wio/common/exception.h"
#include <cstdio>
#include <utility>

namespace wio
{
    void DiagnosticSink::log(const std::string& message, dtlog::log_level)
    {
        const std::lock_guard<std::mutex> lock(m_mutex);
        std::fwrite(message.data(), 1, message.size(), stderr);
        std::fflush(stderr);
    }

    namespace
    {
        thread_local Logger* activeLogger = nullptr;
    }

    Logger::Logger(bool emitMessages)
        : logger_("Wio", "%V%n"), warningCount_(0), errorCount_(0), emitMessages_(emitMessages)
    {
#if defined(_DEBUG) || defined(DEBUG)
        logger_.add_sink(std::make_shared<dtlog::debug_sink>());
#endif
    }

    Logger& Logger::get()
    {
        if (activeLogger)
            return *activeLogger;
        thread_local Logger logger;
        return logger;
    }

    Logger* Logger::exchangeCurrent(Logger* next) noexcept
    {
        return std::exchange(activeLogger, next);
    }

    DiagnosticScope::DiagnosticScope(Logger& logger) noexcept : previous_(Logger::exchangeCurrent(&logger))
    {
    }

    DiagnosticScope::~DiagnosticScope()
    {
        Logger::exchangeCurrent(previous_);
    }

    DiagnosticLogger& Logger::getLogger()
    {
        return logger_;
    }

    void Logger::processTheWarnings()
    {
        if (areTheWarningsBeingTreatedAsErrors())
        {
            processTheErrors<CompilationError>();
        }
        else
        {
            if (warningCount_)
            {
                if (emitMessages_)
                    logger_.warning("{}warning (s) found during compilation.", warningCount_);
                warningCount_ = 0;
            }
        }
    }

    void Logger::beginDiagnosticProbe()
    {
        diagnosticProbeErrorCounts_.push_back(0);
    }

    int32_t Logger::endDiagnosticProbe()
    {
        if (diagnosticProbeErrorCounts_.empty())
            return 0;

        const int32_t errorCount = diagnosticProbeErrorCounts_.back();
        diagnosticProbeErrorCounts_.pop_back();
        return errorCount;
    }

    bool Logger::areTheWarningsBeingTreatedAsErrors() const noexcept
    {
        return warningsAsErrors_;
    }
}
