"""The pseudo terminal of the UI smoke test on Windows: the console's own pseudo console (ConPTY, Windows 10 1809 and newer) through
ctypes, so that nothing but `pyte` has to be installed. ui_smoke.py uses it in the place of the pty module."""
import ctypes
import queue
import subprocess
import threading
from ctypes import wintypes as w

k32 = ctypes.WinDLL("kernel32", use_last_error=True)


class COORD(ctypes.Structure):
    _fields_ = [("X", w.SHORT), ("Y", w.SHORT)]


class STARTUPINFOW(ctypes.Structure):
    _fields_ = [("cb", w.DWORD), ("lpReserved", w.LPWSTR), ("lpDesktop", w.LPWSTR), ("lpTitle", w.LPWSTR), ("dwX", w.DWORD),
                ("dwY", w.DWORD), ("dwXSize", w.DWORD), ("dwYSize", w.DWORD), ("dwXCountChars", w.DWORD), ("dwYCountChars", w.DWORD),
                ("dwFillAttribute", w.DWORD), ("dwFlags", w.DWORD), ("wShowWindow", w.WORD), ("cbReserved2", w.WORD),
                ("lpReserved2", ctypes.c_void_p), ("hStdInput", w.HANDLE), ("hStdOutput", w.HANDLE), ("hStdError", w.HANDLE)]


class STARTUPINFOEXW(ctypes.Structure):
    _fields_ = [("StartupInfo", STARTUPINFOW), ("lpAttributeList", ctypes.c_void_p)]


class PROCESS_INFORMATION(ctypes.Structure):
    _fields_ = [("hProcess", w.HANDLE), ("hThread", w.HANDLE), ("dwProcessId", w.DWORD), ("dwThreadId", w.DWORD)]


def _api(name, restype, *argtypes):
    f = getattr(k32, name)
    f.restype, f.argtypes = restype, list(argtypes)
    return f


CreatePipe = _api("CreatePipe", w.BOOL, ctypes.POINTER(w.HANDLE), ctypes.POINTER(w.HANDLE), ctypes.c_void_p, w.DWORD)
CreatePseudoConsole = _api("CreatePseudoConsole", ctypes.c_long, COORD, w.HANDLE, w.HANDLE, w.DWORD, ctypes.POINTER(w.HANDLE))
ResizePseudoConsole = _api("ResizePseudoConsole", ctypes.c_long, w.HANDLE, COORD)
ClosePseudoConsole = _api("ClosePseudoConsole", None, w.HANDLE)
InitializeProcThreadAttributeList = _api("InitializeProcThreadAttributeList", w.BOOL, ctypes.c_void_p, w.DWORD, w.DWORD,
                                         ctypes.POINTER(ctypes.c_size_t))
UpdateProcThreadAttribute = _api("UpdateProcThreadAttribute", w.BOOL, ctypes.c_void_p, w.DWORD, ctypes.c_size_t, ctypes.c_void_p,
                                 ctypes.c_size_t, ctypes.c_void_p, ctypes.c_void_p)
CreateProcessW = _api("CreateProcessW", w.BOOL, w.LPCWSTR, w.LPWSTR, ctypes.c_void_p, ctypes.c_void_p, w.BOOL, w.DWORD,
                      ctypes.c_void_p, w.LPCWSTR, ctypes.c_void_p, ctypes.POINTER(PROCESS_INFORMATION))
ReadFile = _api("ReadFile", w.BOOL, w.HANDLE, ctypes.c_void_p, w.DWORD, ctypes.POINTER(w.DWORD), ctypes.c_void_p)
WriteFile = _api("WriteFile", w.BOOL, w.HANDLE, ctypes.c_void_p, w.DWORD, ctypes.POINTER(w.DWORD), ctypes.c_void_p)
WaitForSingleObject = _api("WaitForSingleObject", w.DWORD, w.HANDLE, w.DWORD)
GetExitCodeProcess = _api("GetExitCodeProcess", w.BOOL, w.HANDLE, ctypes.POINTER(w.DWORD))
TerminateProcess = _api("TerminateProcess", w.BOOL, w.HANDLE, w.UINT)
CloseHandle = _api("CloseHandle", w.BOOL, w.HANDLE)


class Console:
    """A program in a pseudo console of rows x cols."""

    def __init__(self, argv, env, cwd, rows, cols):
        in_read, in_write, out_read, out_write = w.HANDLE(), w.HANDLE(), w.HANDLE(), w.HANDLE()
        if not CreatePipe(ctypes.byref(in_read), ctypes.byref(in_write), None, 0) or \
                not CreatePipe(ctypes.byref(out_read), ctypes.byref(out_write), None, 0):
            raise ctypes.WinError(ctypes.get_last_error())
        self.console = w.HANDLE()
        hr = CreatePseudoConsole(COORD(cols, rows), in_read, out_write, 0, ctypes.byref(self.console))
        if hr != 0:
            raise OSError("CreatePseudoConsole failed (0x%08x)" % (hr & 0xFFFFFFFF))
        size = ctypes.c_size_t()
        InitializeProcThreadAttributeList(None, 1, 0, ctypes.byref(size))
        attributes = ctypes.create_string_buffer(size.value)
        si = STARTUPINFOEXW()
        si.StartupInfo.cb = ctypes.sizeof(si)
        # (no handles of the test's own: with its output redirected, as under CTest, the program would write there and not to the console)
        si.StartupInfo.dwFlags = 0x100  # STARTF_USESTDHANDLES, all three empty
        si.lpAttributeList = ctypes.cast(attributes, ctypes.c_void_p)
        if not InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, ctypes.byref(size)) or \
                not UpdateProcThreadAttribute(si.lpAttributeList, 0, 0x00020016, self.console, ctypes.sizeof(w.HANDLE), None, None):
            raise ctypes.WinError(ctypes.get_last_error())
        block = ctypes.create_unicode_buffer("".join("%s=%s\0" % kv for kv in sorted(env.items(), key=lambda kv: kv[0].upper())) + "\0")
        line = ctypes.create_unicode_buffer(subprocess.list2cmdline(argv))
        info = PROCESS_INFORMATION()
        # EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT
        if not CreateProcessW(None, line, None, None, False, 0x00080000 | 0x00000400, block, cwd, ctypes.byref(si), ctypes.byref(info)):
            raise ctypes.WinError(ctypes.get_last_error())
        CloseHandle(info.hThread)
        CloseHandle(in_read)
        CloseHandle(out_write)
        self.process, self.pid = info.hProcess, info.dwProcessId
        self.input, self.output = in_write, out_read
        self.chunks = queue.Queue()
        self.closed = False
        # (a blocking read on a thread of its own: pipes cannot be waited on the way select() does)
        threading.Thread(target=self._drain, daemon=True).start()

    def _drain(self):
        buf = ctypes.create_string_buffer(65536)
        n = w.DWORD()
        while ReadFile(self.output, buf, len(buf), ctypes.byref(n), None) and n.value:
            self.chunks.put(buf.raw[:n.value])
        self.chunks.put(b"")

    def read(self, timeout):
        """The next output; None when there is none within `timeout` seconds; b"" when the console is closed."""
        try:
            return self.chunks.get(timeout=timeout)
        except queue.Empty:
            return None

    def write(self, data):
        n = w.DWORD()
        if not WriteFile(self.input, data, len(data), ctypes.byref(n), None):
            raise OSError("the console is closed")

    def resize(self, rows, cols):
        ResizePseudoConsole(self.console, COORD(cols, rows))

    def exit_code(self):
        """None while the program runs."""
        if WaitForSingleObject(self.process, 0) != 0:
            return None
        code = w.DWORD()
        GetExitCodeProcess(self.process, ctypes.byref(code))
        return code.value

    def kill(self):
        if self.closed:
            return
        self.closed = True
        TerminateProcess(self.process, 1)
        WaitForSingleObject(self.process, 10000)
        CloseHandle(self.input)
        ClosePseudoConsole(self.console)   # (the reader thread takes what is left, so this does not stand still)
