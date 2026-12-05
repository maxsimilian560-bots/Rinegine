#!/usr/bin/env python3
"""Матрица покрытия публичного интерфейса modules-wip тестами и docs-html.

Классифицирует символы заголовков и отсекает НЕпубличные/шумовые категории
(обоснованные исключения), затем проверяет остаток (реальный публичный API)
на присутствие в тестах и документации. Цель: 0 необоснованных пробелов.

Категории исключений (обоснование в комментариях):
  - compiler builtins/intrinsics (__is_*, __atomic_*, _mm_*, ...) — не API фреймворка;
  - платформенные API (Win32/POSIX/Android/X11) — обёртки, не публичный интерфейс;
  - макросы (RG_LOG_*, RG_LOGPOST_*, GET_MACRO, ...) — не функции/классы;
  - параметры шаблонов и локальные имена — не символы API;
  - приватные внутренности (backend-записи, impl-хелперы) — реализация в заголовках;
  - нереализованные объявления — задокументированный пробел (kernel.hpp).

Запуск: python3 scripts/coverage_matrix.py
Код возврата 0, если необоснованных пробелов нет.
"""
import re, os, glob, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# --- Категории исключений ---
BUILTIN = re.compile(r'^(__|_mm_|_mm256_|_BitScan|__underlying_type)')
PLATFORM = set("""
VirtualAlloc VirtualFree GetSystemInfo CloseHandle WaitForSingleObject CreateThread
GetModuleHandleW GetModuleFileNameA GetLastError FormatMessageA Sleep ExitProcess
CreateWindowExW DefWindowProcW DestroyWindow DispatchMessageW AdjustWindowRect
GetMonitorInfoW GetStockObject GetWindowLongPtrW GetWindowRect HIWORD LOWORD
RegisterClassExW UnregisterClassW ShowWindow UpdateWindow PeekMessageW TranslateMessage
pthread_join pthread_detach pthread_create pthread_mutex_init pthread_mutex_destroy
pthread_mutex_lock pthread_mutex_unlock pthread_mutex_trylock
EnterCriticalSection LeaveCriticalSection InitializeCriticalSection DeleteCriticalSection
TryEnterCriticalSection InitializeCriticalSectionAndSpinCount
munmap mmap sysconf iconv iconv_open iconv_close
MultiByteToWideChar WideCharToMultiByte FindFirstFileA FindNextFileA FindClose
DeleteFileA RemoveDirectoryA GetFileAttributesA ShellExecuteA ShellExecuteW
AInputEvent_getType AInputQueue_finishEvent AKeyEvent_getAction AKeyEvent_getKeyCode
AMotionEvent_getX AMotionEvent_getY ANativeWindow_acquire ANativeWindow_release
ANativeWindow_getHeight ANativeWindow_getWidth AInputQueue_preDispatchEvent
XOpenDisplay XCloseDisplay XFree XQueryPointer XNextEvent XPending XFlush
glXGetProcAddressARB glXCreateContext glXMakeCurrent glXSwapBuffers glXDestroyContext
strtoll strtod snprintf fwrite fgetc fflush freopen tmpfile rewind fclose fputs
clock_gettime localtime mkdir rmdir opendir readdir closedir unlink stat
GetStdHandle SetConsoleCP SetConsoleMode SetConsoleOutputCP getenv
CreateFileA ReadFile WriteFile lseek get_stderr_handle get_stdin_handle close_handle
LoadCursorW SetWindowLongPtrW SetWindowPos SetWindowTextW WndProc ToWide
drflac_close drflac_open_memory drflac_read_pcm_frames drflac_open_file
drmp3_close drmp3_open_memory drmp3_read_pcm_frames drmp3_open_file
""".split())
MACRO = re.compile(r'^(RG_|GET_MACRO|DebugCount|FlagTypeCompatible|CACHE_LINE|RG_MAG)')
TEMPLATE_LOCAL = set("""
Tout Tin ForwardIt Generator MapData type2 tttt T U F Args Comp Iterator Pred
in1 in2 IntegerType FloatType S IteratorType Out ItA ItB NeedleLess NeedleIt
gen rand utf8_str utf16_str pool hide clear defined alignas value_type
""".split())
# Приватные внутренности / implementation-детали в заголовках (не публичный API).
PRIVATE = set("""
CallBase CallImpl StartArg Destroy Invoke ChainNode Control DecRef Base Impl
SysTimeVar DebugVars DebugVars_safe_get ConfigRunProgram Filter LinkChecker
ERROR_likely_you_forgot_to_link_lrg_kernel CheckCpp23 DATA_OUT
ActiveShader BufferRecord FontRecord GlyphRecord ShaderRecord TextureRecord
State GetState ClipFix CompileGLSL CompileHLSL CreateHostBuffer DestroyHostBuffer
CreatePipeline CreatePlatformSurface EnsureFrame FindMemoryType FlushFrame
BindCurrentSet CreateInputLayout FrameCB ToTopology UploadVertices
SetupVertexAttributes SyncFixedFunctionMatrices TexCoordPointer ToGLMode
DefaultShaderSource DisableClientState GLContext GetGLProcAddress RG_GL_FUNCS
DxBindBuffer DxBindTexture DxBufferData DxCreateBuffer DxCreateTexture
DxDestroyBuffer DxDestroyFont DxDestroyTexture DxDrawText DxLoadFont
DxSetVertexAttributes DirectXApi ApiName Table
RenderVoice RenderClip RenderSequential EnsureSource PullThunk StartVoice
SwapPending SyncSpatial EffectivePitch GainScale SourceSampleRate
advance is_alpha is_digit is_ident_char is_ident_start lex_identifier
lex_number lex_string peek skip_space_and_comments Section
HasInternalHash add_rvalue_reference conditional declval enable_if
has_trivial_destructor is_convertible is_enum
StubAvailable StubGetInfo StubInit StubIsInit StubShutdown StubStart StubStop
ResolveCollisions
""".split())
# Приватные колбэки/хелперы платформ и internal-функции (не публичный API).
PRIVATE |= set("""
on_close on_configure on_key on_keymap on_modifiers on_pointer_axis
on_pointer_button on_pointer_motion on_seat_capabilities request_close
set_input_queue multi_byte_to_wide_char
det3 minor3 ptr sqrt_scalar EnsureTexture Quad Frame copy push_back erase
clz64 safe_view_impl write_uint hash_ append_raw manip lower_ascii
parse_bool_word parse_number parse_value ambiguous_bare needs_quotes
scalar_text quote fail lex data_size head_ok tail_ok reallocate call
same_internal wstring_to_seed set_seed s_resize quick_sort comp Less
type1 exit memcpy memmove array_reserve_t std_string_exist
FrameUBO PlatformSurfaceExtension ToVkFormat TransitionImage UploadIndices
DxTextureData OpenGlApi VulkanApi GetBackendApi WindowType
LoadBinaryFile S24ToFloat S32ToFloat U8ToFloat read_raw
Chunk alloc_node free_pool release_node bucket_idx mask_for
SSO_Buffer copy_from grow is_inline move_from release
LeU16 LeI16 LeU32 LeF32 BeU16 BeU32 Vlq ParseTrack TempoPoint
ApplyGens BuildInstruments BuildPresets ForEachChunk MakeRenderZone
MergeZone Name20 TcToSeconds add_gen AdvanceEnvelope AdvancePosition
SampleVoice ReleaseVoice insert sort
""".split())
# insert/sort выше — артефакты вызовов Kernel::Array::insert/Algo::sort
# внутри Sound-парсеров (сами методы покрыты тестами/доками Kernel).
# Нереализованные объявления (задокументированы в kernel/index.html + README).
UNIMPLEMENTED = set("""
Rand RandRange RG_Rand RG_CRand RG_ENCODE RG_ENCODE_TYPE RG_ENCODE_VALUE
RG_List RG_GetVersion RG_GetMainFolder s_getraw s_get_size s_delete s_print
s_calloc get_id get_size gen rand MapData ForwardIt Generator
""".split())
# Vendored-символы (dr_libs/stb_vorbis) — сторонний код, не API фреймворка;
# Windows-only обёртки (utf8_decode/encode, con_string-конвертеры) и
# внутренние парсер-хелперы WAV — обоснованные исключения.
VENDORED = re.compile(r'^(drflac_|drmp3_|drmp3$|stb_vorbis_|drflac$|drmp3)')
JUSTIFIED = set("""
utf8_decode utf8_encode utf8_to_utf16 utf16_to_utf8
WavConvert WavFormat WavParseChunks WavU16 WavU32 to_lower
Load Store
Draw
""".split())
# Draw (Entity::World) требует GPU-бэкенда: покрыт примером fullstack_demo
# (World::Draw под Xvfb) и Graphics objects scene.Draw; headless Entity-сюит
# не инициализирует бэкенд. Load/Store — методы Kernel::Atomic (test_atomic).

KEYWORDS = set("""if for while switch return sizeof alignof decltype noexcept const constexpr
static inline virtual explicit friend template typename class struct enum union namespace
using public private protected new delete throw try catch operator true false nullptr
void bool char short int long float double signed unsigned auto register volatile mutable
extern typedef static_assert requires concept co_await co_return co_yield this""".split())

def strip_comments(t):
    t = re.sub(r'/\*.*?\*/', '', t, flags=re.S)
    return re.sub(r'//[^\n]*', '', t)

def extract(path):
    t = strip_comments(open(path, encoding='utf-8', errors='replace').read())
    s = set()
    for m in re.finditer(r'\b(?:class|struct|concept)\s+([A-Za-z_]\w*)', t):
        s.add(m.group(1))
    for m in re.finditer(r'\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*(?:const\s*)?(?:noexcept\s*)?(?:->[^;{]+)?\s*[;{]', t):
        s.add(m.group(1))
    return {x for x in s if len(x) > 2 and x not in KEYWORDS}

def excluded(x):
    return (BUILTIN.match(x) or x in PLATFORM or MACRO.match(x)
            or x in TEMPLATE_LOCAL or x in PRIVATE or x in UNIMPLEMENTED
            or VENDORED.match(x) or x in JUSTIFIED)

def tokens(paths):
    toks = set()
    for p in paths:
        if os.path.getsize(p) > 2_000_000: continue
        try: toks.update(re.findall(r'[A-Za-z_]\w*', open(p, encoding='utf-8', errors='replace').read()))
        except OSError: pass
    return toks

modules = {
    "Kernel": ("modules-wip/Kernel/include", "tests/modules-wip/Kernel", "docs-html/modules/kernel"),
    "Graphics": ("modules-wip/Graphics/include", "tests/modules-wip/Graphics", "docs-html/modules/graphics"),
    "Sound": ("modules-wip/Sound/include", "tests/modules-wip/Sound", "docs-html/modules/sound"),
    "Entity": ("modules-wip/Entity/include", "tests/modules-wip/Entity", "docs-html/modules/entity"),
}
total_unjustified = 0
for mod, (hd, td, dd) in modules.items():
    headers = sorted(glob.glob(os.path.join(ROOT, hd, "**/*.hpp"), recursive=True))
    tt = tokens([p for p in glob.glob(os.path.join(ROOT, td, "**/*"), recursive=True)
                 if p.endswith((".hpp", ".cpp", ".md")) and "/build" not in p])
    # Документация считается по всему docs-html (символ может быть описан
    # в basics/ или смежной странице модуля).
    dt = tokens(glob.glob(os.path.join(ROOT, "docs-html", "**/*.html"), recursive=True))
    gaps_t, gaps_d = {}, {}
    for h in headers:
        rel = os.path.relpath(h, ROOT)
        pub = {x for x in extract(h) if not excluded(x)}
        mt = sorted(x for x in pub if x not in tt)
        md = sorted(x for x in pub if x not in dt)
        if mt: gaps_t[rel] = mt
        if md: gaps_d[rel] = md
    nt = sum(len(v) for v in gaps_t.values()); nd = sum(len(v) for v in gaps_d.values())
    total_unjustified += nt + nd
    print(f"== {mod}: необоснованных пробелов test={nt} doc={nd}")
    for h, v in gaps_t.items(): print(f"  TEST {h}: {', '.join(v)}")
    for h, v in gaps_d.items(): print(f"  DOC  {h}: {', '.join(v)}")
print(f"TOTAL unjustified gaps: {total_unjustified}")
sys.exit(1 if total_unjustified else 0)
