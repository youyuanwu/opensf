#pragma once

#define PLBConfigScopeChange(key, type, newValue) \
    class ScopeChangeClass##key \
    { \
    public: \
    ScopeChangeClass##key() : original_(PLBConfig::GetConfig().key) {} \
    ~ScopeChangeClass##key() { SetValue(original_); } \
    void SetValue(type value) { PLBConfig::GetConfig().key = value; } \
    private: \
    type original_; \
    } ScopeChangeObject##key; \
    ScopeChangeObject##key.SetValue(newValue);

#define PLBConfigScopeModify(key, newValue) \
    ScopeChangeObject##key.SetValue(newValue);
