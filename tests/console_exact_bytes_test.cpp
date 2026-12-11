#include "detail/io_detail/file_text_writer.h"

#include <iostream>
#include <string>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

int main()
{
    using namespace std::string_literals;
    FILE* file = std::tmpfile();
    if (!file)
        return 1;
#ifdef _WIN32
    _setmode(_fileno(file), _O_TEXT);
#endif
    // Earlier buffered host output must stay before the Wio bytes. The writer
    // must preserve the host descriptor mode, not globally switch stdout.
    std::fwrite("before|", 1, 7, file);
    wio::runtime::console::detail::FileTextWriter writer(file);
    const std::string payload = "line\r\nraw\nsolo\r|\0utf8:\xc4\xb0"s;
    const auto written = writer.Write(payload);
    if (!written || written.Value().Requested != payload.size() || written.Value().Processed != payload.size())
        return 2;
#ifdef _WIN32
    const int previous = _setmode(_fileno(file), _O_BINARY);
    if (previous != _O_TEXT)
        return 3;
    _setmode(_fileno(file), previous);
#endif
    std::fwrite("|after\n", 1, 7, file);
    if (!writer.Flush())
        return 4;
    std::rewind(file);
#ifdef _WIN32
    _setmode(_fileno(file), _O_BINARY);
#endif
    std::string bytes;
    char buffer[128];
    while (const auto count = std::fread(buffer, 1, sizeof(buffer), file))
        bytes.append(buffer, count);
    std::fclose(file);
    const std::string expected = "before|" + payload +
#ifdef _WIN32
        "|after\r\n";
#else
        "|after\n";
#endif
    if (bytes != expected)
    {
        std::cerr << "Text writer changed bytes or reordered host stdio\n";
        return 5;
    }
    return 0;
}
