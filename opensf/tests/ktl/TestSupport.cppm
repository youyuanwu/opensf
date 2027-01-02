export module opensf.ktl.test_support;
import std;
import opensf.ktl.memory;

export {
inline constexpr std::uint32_t MaxParameterNameLength = 32;
inline constexpr std::uint32_t MaxParameters = 32;
inline constexpr std::uint32_t MaxValueLength = 256;
inline constexpr std::uint32_t MaxValuesPerParam = 32;
inline constexpr std::uint32_t MaxTokenBuffer = 512;

class Parameter
{
public:
    explicit Parameter(KAllocator& allocator) : _Allocator(allocator) {}
    Parameter(Parameter const&) = delete;
    Parameter& operator=(Parameter const&) = delete;
    ~Parameter();

    bool InsertValue(wchar_t const* token);

    wchar_t _Name[MaxParameterNameLength + 1]{};
    std::uint32_t _ValueCount = 0;
    wchar_t const* _Values[MaxValuesPerParam]{};

private:
    KAllocator& _Allocator;
};

class CmdLineParser
{
public:
    explicit CmdLineParser(KAllocator& allocator) : _Allocator(allocator) {}
    bool Parse(int argc, wchar_t* argv[]);
    bool Parse(wchar_t const* raw);
    void Reset();
    bool GetErrorInfo(std::uint32_t* position, wchar_t const** message) const;
    std::uint32_t ParameterCount() const { return _ParamCount; }
    Parameter* GetParam(std::uint32_t index) const
    {
        return index < _ParamCount ? _Params[index].get() : nullptr;
    }

private:
    KAllocator& _Allocator;
    wchar_t const* _Src = nullptr;
    wchar_t const* _ErrorMsg = nullptr;
    std::uint32_t _CharPos = 0;
    KUniquePtr<Parameter> _Params[MaxParameters];
    std::uint32_t _ParamCount = 0;
    wchar_t _TokenBuffer[MaxTokenBuffer]{};
    std::uint32_t _TokenBufferPos = 0;

    wchar_t PeekChar() const { return *_Src; }
    bool EndOfInput() const { return !*_Src; }
    bool EmitParam();
    void AppendValue(wchar_t c);
    bool EmitValue();
    wchar_t NextChar();
    void ResetValueAccumulator();
};

ktl::StatusCode KtlTraceRegister();
void KtlTraceUnregister();
}
