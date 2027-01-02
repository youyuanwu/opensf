module opensf.ktl.test_support;
import std;
import opensf.ktl.memory;
import opensf.ktl.trace;
import opensf.ktl.utf;
import opensf.os.process;
import opensf.os.system;

namespace
{
    bool Space(wchar_t c) { return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n'; }
    bool IdentifierStart(wchar_t c) { return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || c == L'_'; }
    bool IdentifierChar(wchar_t c) { return IdentifierStart(c) || (c >= L'0' && c <= L'9'); }
    constexpr auto invalidSwitch = L"Invalid switch character : must be alphanumeric or _";
}

Parameter::~Parameter()
{
    for (std::uint32_t i = 0; i < _ValueCount; ++i) { _deleteArray(const_cast<wchar_t*>(_Values[i])); }
}

bool Parameter::InsertValue(wchar_t const* token)
{
    if (!token || _ValueCount == MaxValuesPerParam) { return false; }
    if (!*token) { return true; }
    std::wstring_view value(token);
    if (value.size() > MaxValueLength) { return false; }
    auto count = static_cast<std::uint32_t>(value.size() + 1);
    auto copy = _newArray<wchar_t>(KTL_TAG_CMDLINE, _Allocator, count);
    if (!copy) { return false; }
    std::copy_n(token, count, copy);
    _Values[_ValueCount++] = copy;
    return true;
}

bool CmdLineParser::Parse(int argc, wchar_t* argv[])
{
    std::wstring command;
    for (int i = 0; i < argc; ++i)
    {
        if (!argv[i]) { _ErrorMsg = L"Null String"; return false; }
        std::wstring_view argument(argv[i]);
        if (argument.size() >= 8192) { _ErrorMsg = L"Argument too long"; return false; }
        command.append(argument);
        command.push_back(L' ');
    }
    return Parse(command.c_str());
}

void CmdLineParser::Reset()
{
    while (_ParamCount) { _Params[--_ParamCount].reset(); }
    _Src = nullptr;
    _ErrorMsg = nullptr;
    _CharPos = 0;
}

bool CmdLineParser::GetErrorInfo(std::uint32_t* position, wchar_t const** message) const
{
    *message = _ErrorMsg;
    *position = _CharPos;
    return _ErrorMsg != nullptr;
}

bool CmdLineParser::EmitParam()
{
    if (_TokenBufferPos > MaxParameterNameLength) { _ErrorMsg = L"Parameter name too long"; return false; }
    if (_ParamCount == MaxParameters) { _ErrorMsg = L"Too many parameters"; return false; }
    auto& param = _Params[_ParamCount];
    param.reset(new (KTL_TAG_CMDLINE, _Allocator) Parameter(_Allocator));
    if (!param) { _ErrorMsg = L"Parameter allocation failed"; return false; }
    std::copy_n(_TokenBuffer, _TokenBufferPos + 1, param->_Name);
    ++_ParamCount;
    return true;
}

void CmdLineParser::AppendValue(wchar_t c)
{
    if (_TokenBufferPos == MaxTokenBuffer - 1) { return; }
    _TokenBuffer[_TokenBufferPos++] = c;
    _TokenBuffer[_TokenBufferPos] = 0;
}

bool CmdLineParser::EmitValue()
{
    if (_TokenBufferPos > MaxValueLength) { _ErrorMsg = L"Parameter value too long"; return false; }
    auto& param = _Params[_ParamCount - 1];
    if (param->_ValueCount == MaxValuesPerParam) { _ErrorMsg = L"Too many values for the parameter"; return false; }
    if (!param->InsertValue(_TokenBuffer)) { _ErrorMsg = L"Value allocation failed"; return false; }
    return true;
}

wchar_t CmdLineParser::NextChar()
{
    if (!*_Src) { return 0; }
    ++_CharPos;
    return *++_Src;
}

void CmdLineParser::ResetValueAccumulator()
{
    _TokenBufferPos = 0;
    _TokenBuffer[0] = 0;
}

bool CmdLineParser::Parse(wchar_t const* RawString)
{
    // This parser models a simple DFA, and the enum holds the current 'state'.
    //
    enum { eWaitingSwitch,       // Waiting for a - or /
           eSwitch,              // Recognized precisely one - or /
           eSwitchIdentStart,    // Waiting for switch identifier first character [a-zA-Z_]
           eSwitchIdent,         // In the middle of a switch identifier [a-zA-Z_0-9]
           ePostIdent,           // Whitespace after switch identifer is completed; either another switch or value of previous switch
           eContiguousValue,     // Found an non-switch, so we must be recognizing a value for the previous switch
           eSingleQuotedString,  // Found a string beginning with ', so we look for a closing '
           eDoubleQuotedString,  // Found a string beginning with ", so we look for a closing ", except for escaped string
           ePossibleEscape,      // Found an \ in the middle of a string, so allow a quote.  If a double quote not found, emit \ plus whatever was found.
           eError,               // An error in the sequence
           eDone                 // Finished, all is well
         } 
         eState = eWaitingSwitch;

    if (!RawString)
    {
        _ErrorMsg = L"Null String";
        return false;
    }

    _Src = RawString;
    _CharPos = 0;
    _ErrorMsg = nullptr;

    while (eState != eError && eState != eDone)
    {
        switch (eState)
        {
        case eWaitingSwitch:
            if (EndOfInput())
            {
                eState = eDone;
                continue;
            }
            if (Space(PeekChar()))
            {
                NextChar();
                continue; 
            }
            eState = eSwitch;
            continue;

        // Recognize a command line switch start
        case eSwitch:
            if (PeekChar() == L'/' || PeekChar() == '-')
            {
                eState = eSwitchIdentStart;
                NextChar();
                continue;
            }
            else
            {
                eState = eError;
                _ErrorMsg = L"Expecting a parameter switch: - or /";
                continue;
            }

        // We have recognized the switch char, so extract the first char of identifier
        case eSwitchIdentStart:
            if (EndOfInput())
            {
                eState = eError;
                _ErrorMsg = L"Missing switch identifier character : must be alphanumeric or _";
                continue;
            }
            if (!IdentifierStart(PeekChar()))
            {
                eState = eError;
                _ErrorMsg = invalidSwitch;
                continue;
            }
            eState = eSwitchIdent;
            ResetValueAccumulator();
            AppendValue(PeekChar());
            NextChar();
            continue;

        // We have recognized the first switch ident character; keep going
        case eSwitchIdent:
            if (EndOfInput())
            {
                // End of input, finish up the current switch and exit.
                
                if (!EmitParam())
                {
                    eState = eError;
                    break;
                }
                eState = ePostIdent;
                continue;
            }
            // If still in the ident, add it to the token 
            if (IdentifierChar(PeekChar()))
            {
                AppendValue(PeekChar());
                NextChar();
                continue;
            }
            
            // Done with the switch
            if (Space(PeekChar()))
            {
                // Emit new parameter object

                if (!EmitParam())
                {
                    eState = eError;
                    break;
                }
                eState = ePostIdent;
                NextChar();
                continue;
            }

            // Otherwise, some kind of error
            eState = eError;
            _ErrorMsg = invalidSwitch;
            continue;

        // We have recognized a full switch and its name, but don't know
        // whether we are going for a value or a new switch
        //
        case ePostIdent:
            if (EndOfInput())
            {
                eState = eDone;
                continue;
            }

            // If we are back to recognizing switches
            if (PeekChar() == L'/' || PeekChar() == L'-')
            {
                eState = eSwitch;
                continue;
            }

            // Still waiting to find out...
            if (Space(PeekChar()))
            {
                NextChar();
                continue;  // Still Don't KNow
            }

            // Ah, we are entering a quoted string
            if (PeekChar() == L'"')
            {
                eState = eDoubleQuotedString;
                ResetValueAccumulator();
                NextChar();
                continue;
            }

            // Entering a singly quoted string
            if (PeekChar() == L'\'')
            {
                NextChar();
                ResetValueAccumulator();
                eState = eSingleQuotedString;
                continue;
            }
            else
            {
                ResetValueAccumulator();
                AppendValue(PeekChar());
                NextChar();
                eState = eContiguousValue;
                continue;
            }
        
        case eContiguousValue:
            if (EndOfInput())
            {
                if (!EmitValue())
                {
                    eState = eError;
                    break;
                }
                eState = eDone;
                continue;
            }
            if (Space(PeekChar()))
            {
                if (!EmitValue())
                {
                    eState = eError;
                    break;
                }       
                eState = ePostIdent;
                continue;
            }
            AppendValue(PeekChar());
            NextChar();
            continue;
            

        case eDoubleQuotedString:
            if (EndOfInput())
            {
                eState = eError;
                _ErrorMsg = L"Unterminated string";
                break;;
            }

            if (PeekChar() == L'"')
            {
                eState = ePostIdent;
                if (!EmitValue())
                {
                    eState = eError;
                    break;
                }
                NextChar();
                continue;
            }
            AppendValue(PeekChar());
            NextChar();
            continue;

        case eSingleQuotedString:
            if (EndOfInput())
            {
                eState = eError;
                _ErrorMsg = L"Unterminated string";
                break;;
            }

            if (PeekChar() == L'\'')
            {
                eState = ePostIdent;
                if (!EmitValue())
                {
                    eState = eError;
                    break;
                }
                
                NextChar();
                continue;
            }
            AppendValue(PeekChar());
            NextChar();
            continue;


        case ePossibleEscape:
            if (PeekChar() == L'"')
            {
                eState = ePostIdent;
                if (!EmitValue())
                {
                    eState = eError;
                    break;
                }
                NextChar();
                continue;
            }
            AppendValue(PeekChar());
            NextChar();
            continue;

        default:
            eState = eError;
            break;
        }
    }

    _Src = nullptr;
    return eState == eDone;
}



//
// Support for redirecting KTL traces to a file when running under a
// unit test
//
static std::ofstream traceFile;
static std::mutex traceLock;

//
// Format of a trace line in a .trace file:
// date time,Type,ThreadId,ProcessId,TraceType,TraceText
// example: 2018-8-17 09:05:43.233,Informational,4284,4,.CHECKPOINT_WDATA_INFORMATIONAL,Checkpoint (Activity Id:0) (Message:=CloseServiceFSM) (Status:=0) (D1:=2) (D2:=ffffe0006b17d870) (D3:=0) (D4:=0) (Function:OverlayManager::CloseServiceFSM) (Line:407) (File:x:\bt\961135\repo\src\prod\src\ktllogger\sys\ktlshim\overlaymanager.cpp)
//
static constexpr const char* levels[] =
{
    "Silent",
    "Critical",
    "Error",
    "Warning",
    "Informational",
    "Noise"
};

void KtlTraceCallbackRoutine(
    /* [in] */ wchar_t const* TypeText,
    /* [in] */ std::uint16_t Level,
    /* [in] */ char const* Text
   )
{
    std::lock_guard guard(traceLock);
    ktl::DebugAssert([] { return traceFile.is_open(); });
    std::tm local{};
    ktl::Invariant(opensf::os::calendar_time(std::time(nullptr), true, local), "Failed to read local time");
    auto level = Level < std::size(levels) ? levels[Level] : "Unknown";
    std::string line(Text);
    std::replace(line.begin(), line.end(), '\n', ' ');
    traceFile << std::put_time(&local, "%Y-%m-%d %H:%M:%S") << ',' << level << ','
              << opensf::os::thread_id() << ',' << opensf::os::process_id() << ','
              << Utf16To8(TypeText) << ',' << line << std::endl;
    ktl::Invariant(traceFile.good(), "Trace write failed");
}


ktl::StatusCode KtlTraceRegister()
{
    std::error_code error;
    auto path = std::filesystem::current_path(error) / "ktl.trace";
    if (error) { return ktl::status::unsuccessful; }
    std::printf("Ktl traces will be saved to %s\n", reinterpret_cast<const char*>(path.u8string().c_str()));
    traceFile.open(path);
    if (!traceFile)
    {
        return ktl::status::unsuccessful;
    }

    RegisterKtlTraceCallback(KtlTraceCallbackRoutine);
    return ktl::status::success;
}

void KtlTraceUnregister()
{
    RegisterKtlTraceCallback(nullptr);
    traceFile.close();
    ktl::Invariant(traceFile.good(), "Trace close failed");
}
