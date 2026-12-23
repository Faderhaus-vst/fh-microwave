#pragma once

/** Die Parameter-IDs aus SPEC §3, an einer Stelle. Processor und Editor
    greifen beide hierauf zu, damit ein Tippfehler beim Bauen auffaellt und
    nicht erst als stumme Attachment-Assertion zur Laufzeit. */
namespace pid
{
inline constexpr const char* mode    = "mode";
inline constexpr const char* preGain = "preGain";

inline constexpr const char* clipThreshold = "clipThreshold";
inline constexpr const char* clipMix       = "clipMix";
inline constexpr const char* clipOutput    = "clipOutput";
inline constexpr const char* clipCurve     = "clipCurve";

inline constexpr const char* fdThres = "fdThres";
inline constexpr const char* fdMix   = "fdMix";
inline constexpr const char* fdPost  = "fdPost";
inline constexpr const char* fdType  = "fdType";

inline constexpr const char* taHeat  = "taHeat";
inline constexpr const char* taBias  = "taBias";
inline constexpr const char* taTone  = "taTone";
inline constexpr const char* taClass = "taClass";

inline constexpr const char* tcDetail = "tcDetail";
inline constexpr const char* tcLowCut = "tcLowCut";
inline constexpr const char* tcSub    = "tcSub";
inline constexpr const char* tcCurve  = "tcCurve";

inline constexpr const char* boDetail = "boDetail";
inline constexpr const char* boLowCut = "boLowCut";
inline constexpr const char* boCrush  = "boCrush";
inline constexpr const char* boCurve  = "boCurve";

inline constexpr const char* wfFold   = "wfFold";
inline constexpr const char* wfSquash = "wfSquash";
inline constexpr const char* wfKick   = "wfKick";
inline constexpr const char* wfShape  = "wfShape";

inline constexpr const char* bypass = "bypass";
}
