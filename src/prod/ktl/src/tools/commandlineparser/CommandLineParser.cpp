// CommandLineParser.cpp : Defines the entry point for the console application.
//

#pragma once
#include "CommandLineParser.h"

import std;
import opensf.os.process;
import opensf.os.system;

    void Parameter::InsertValue(LPCWSTR Token)
    {
        if (!Token || !*Token || _ValueCount == MaxValuesPerParam) { return; }
        std::wstring_view value(Token);
        if (value.size() > MaxValueLength) { return; }
        auto copy = _new(KTL_TAG_CMDLINE, _Allocator) wchar_t[value.size() + 1];
        if (!copy) { return; }
        std::copy_n(Token, value.size() + 1, copy);
        _Values[_ValueCount++] = copy;
    }

    CmdLineParser::CmdLineParser(KAllocator& Allocator) 
        :   _Allocator(Allocator)
    {
        Zero();
    }
       
    CmdLineParser::~CmdLineParser() 
    {
        Cleanup();
    }


    // Parse()
    //
    // This overload parses the type of command-line received from main()
    // 
    BOOLEAN CmdLineParser::Parse(int Argc, /* [in][size_is(Argc)] */ wchar_t* Argv[])
    {
        std::wstring command;
        for (int i = 0; i < Argc; i++)
        {
            if (!Argv[i]) { return false; }
            std::wstring_view argument(Argv[i]);
            if (argument.size() >= 8192) { return false; }
            command.append(argument);
            command.push_back(L' ');
        }
        return Parse(command.data());
    }
       
    // Parse()
    //
    // This overload parses a raw string.  The string must be
    // NULL-terminated.
    //
    //BOOLEAN Parse(wchar_t* RawString); 
    
    // Reset
    //
    // Empties the object and readies it for another parsing.
    //
    void CmdLineParser::Reset()
    {
        Cleanup();
    }

    // GetErrorInfo
    //
    // Used if Parse() return FALSE indicating an error
    // in the command line.  
    //
    // Return value:
    //   TRUE if there was an error and a message was returned.
    //       
    //   FALSE if there was nothing wrong with the command line.
    //
    // The message is statically allocated and does not need to be freed.
    //
    BOOLEAN CmdLineParser::GetErrorInfo(ULONG *CharPos, /* [out] */ LPWSTR* Message)
    {
        *Message = _ErrorMsg;
        *CharPos = _CharPos;
        return true;
    }

    // Get output from parsing.
    //
    // Returns the number of parameter objects.
    //
    ULONG CmdLineParser::ParameterCount() { return _ParamCount; }
       
    // GetParam()
    //
    // Retrieves the parameter at the specified index.
    // Returns NULL if the Index is invalid.
    //
    Parameter* CmdLineParser::GetParam(ULONG Index)
    {
        return _Params[Index];
    }

//private:

    // Functions

    wchar_t   CmdLineParser::PeekChar() { return *_Src; }
    BOOLEAN   CmdLineParser::EndOfInput() { return *_Src ? false: true; }
    wchar_t*  CmdLineParser::CurrentLoc() { return _Src; }
    
    BOOLEAN CmdLineParser::EmitParam() 
    {
        if (_TokenBufferPos > MaxParameterNameLength)
        {
            _ErrorMsg = (LPWSTR) _Msg_ParameterNameTooLong;
            return false;
        }

        if (_ParamCount == MaxParameters)
        {
            _ErrorMsg = (LPWSTR) _Msg_TooManyParameters;
            return false;
        }
        _Params[_ParamCount] = _new(KTL_TAG_CMDLINE, _Allocator) Parameter(_Allocator);
        if (!_Params[_ParamCount]) { return false; }
        std::copy_n(_TokenBuffer, _TokenBufferPos + 1, _Params[_ParamCount]->_Name);
        _ParamCount++;
        return true;
    }


    void CmdLineParser::Cleanup() 
    {
        for (ULONG i = 0; i < MaxParameters; i++)
        {
            _delete(_Params[i]);
        }
        Zero();
    }

    void CmdLineParser::Zero()
    {
        for (ULONG i = 0; i < MaxParameters; i++)
        {
            _Params[i] = nullptr;
        }
        _ParamCount = 0;
        _Src = 0;
        _ErrorMsg = 0;
        _CharPos = 0;
    }


    void CmdLineParser::AppendValue(wchar_t c) 
    {
       if (_TokenBufferPos == MaxTokenBuffer - 1) { return; }
       _TokenBuffer[_TokenBufferPos++] = c;
       _TokenBuffer[_TokenBufferPos] = 0;
    }

    BOOLEAN CmdLineParser::EmitValue()
    {
        if (_TokenBufferPos > MaxValueLength)
        {
            _ErrorMsg = (LPWSTR) _Msg_ValueTooLong;
            return false;
        }

        if (_Params[_ParamCount-1]->_ValueCount == MaxValuesPerParam)
        {
            _ErrorMsg = (LPWSTR) _Msg_TooManyValues;
            return false;
        }

        _Params[_ParamCount-1]->InsertValue(_TokenBuffer);

        return true;
    }

    wchar_t CmdLineParser::NextChar()
    {
        if (!*_Src) return 0; // End of input
        _CharPos++;
        _Src++;
        return *_Src;
    }


    void CmdLineParser::ResetValueAccumulator()
    {
        _TokenBufferPos = 0;
        _TokenBuffer[0] = 0;
    }


const wchar_t* CmdLineParser::_Msg_InvalidSwitchIdent   = L"Invalid switch character : must be alphanumeric or _";
const wchar_t* CmdLineParser::_Msg_MissingSwitchIdent   = L"Missing switch identifier character : must be alphanumeric or _";
const wchar_t* CmdLineParser::_Msg_ExpectingSwitch      = L"Expecting a parameter switch: - or /";
const wchar_t* CmdLineParser::_Msg_UnterminatedString   = L"Unterminated string";
const wchar_t* CmdLineParser::_Msg_NullString           = L"Null String";
const wchar_t* CmdLineParser::_Msg_TooManyParameters    = L"Too many parameters";
const wchar_t* CmdLineParser::_Msg_TooManyValues        = L"Too many values for the parameter";
const wchar_t* CmdLineParser::_Msg_ParameterNameTooLong = L"Parameter name too long";
const wchar_t* CmdLineParser::_Msg_ValueTooLong         = L"Parameter value too long";



BOOLEAN CmdLineParser::Parse(/* [in][optional] */ LPWSTR RawString)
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
        _ErrorMsg = (LPWSTR) _Msg_NullString;
        return false;
    }

    _Src = RawString;
    _CharPos = 0;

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
            if (iswspace(PeekChar()))  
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
                _ErrorMsg = (LPWSTR) _Msg_ExpectingSwitch;
                continue;
            }

        // We have recognized the switch char, so extract the first char of identifier
        case eSwitchIdentStart:
            if (EndOfInput())
            {
                eState = eError;
                _ErrorMsg = (LPWSTR) _Msg_MissingSwitchIdent;
                continue;
            }
            if (! (iswalpha(PeekChar()) || PeekChar() == '_'))
            {
                eState = eError;
                _ErrorMsg = (LPWSTR) _Msg_InvalidSwitchIdent;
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
            if (iswalnum(PeekChar()) || PeekChar() == '_')
            {
                AppendValue(PeekChar());
                NextChar();
                continue;
            }
            
            // Done with the switch
            if (iswspace(PeekChar()))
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
            _ErrorMsg = (LPWSTR) _Msg_InvalidSwitchIdent;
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
            if (iswspace(PeekChar()))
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
            if (iswspace(PeekChar()))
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
                _ErrorMsg = (LPWSTR) _Msg_UnterminatedString;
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
                _ErrorMsg = (LPWSTR) _Msg_UnterminatedString;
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

    if (eState == eDone) return true;
    else return false;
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

VOID KtlTraceCallbackRoutine(
    /* [in] */ LPCWSTR TypeText,
    /* [in] */ USHORT Level,
    /* [in] */ LPCSTR Text
   )
{
    std::lock_guard guard(traceLock);
    KAssert(traceFile.is_open());
    std::tm local{};
    KInvariant(opensf::os::calendar_time(std::time(nullptr), true, local));
    auto level = Level < std::size(levels) ? levels[Level] : "Unknown";
    std::string line(Text);
    std::replace(line.begin(), line.end(), '\n', ' ');
    traceFile << std::put_time(&local, "%Y-%m-%d %H:%M:%S") << ',' << level << ','
              << opensf::os::thread_id() << ',' << opensf::os::process_id() << ','
              << Utf16To8(TypeText) << ',' << line << std::endl;
    KInvariant(traceFile.good());
}


NTSTATUS KtlTraceRegister()
{
    std::error_code error;
    auto path = std::filesystem::current_path(error) / "ktl.trace";
    if (error) { return STATUS_UNSUCCESSFUL; }
    printf("Ktl traces will be saved to %s\n", reinterpret_cast<const char*>(path.u8string().c_str()));
    traceFile.open(path);
    if (!traceFile)
    {
        return(STATUS_UNSUCCESSFUL);
    }

    RegisterKtlTraceCallback(KtlTraceCallbackRoutine);
    return(STATUS_SUCCESS);
}

VOID KtlTraceUnregister()
{
    RegisterKtlTraceCallback(nullptr);
    traceFile.close();
    KInvariant(traceFile.good());
}
