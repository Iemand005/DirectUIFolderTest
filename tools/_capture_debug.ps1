param(
    [Parameter(Mandatory = $true)]
    [string]$LogPath,
    [int]$Seconds = 15
)

$source = @'
using System;
using System.IO;
using System.Text;
using System.Runtime.InteropServices;

public static class DbgCapture
{
    [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    static extern IntPtr CreateEvent(IntPtr attrs, bool manualReset, bool initialState, string name);

    [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    static extern IntPtr OpenEvent(uint access, bool inherit, string name);

    [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    static extern IntPtr CreateFileMapping(IntPtr hFile, IntPtr attrs, uint protect, uint maxHigh, uint maxLow, string name);

    [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    static extern IntPtr OpenFileMapping(uint access, bool inherit, string name);

    [DllImport("kernel32.dll", SetLastError = true)]
    static extern IntPtr MapViewOfFile(IntPtr mapping, uint access, uint offHigh, uint offLow, UIntPtr bytes);

    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool UnmapViewOfFile(IntPtr view);

    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool SetEvent(IntPtr ev);

    [DllImport("kernel32.dll", SetLastError = true)]
    static extern uint WaitForSingleObject(IntPtr ev, uint ms);

    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool CloseHandle(IntPtr h);

    public static void Run(string logPath, int seconds)
    {
        IntPtr ready = CreateEvent(IntPtr.Zero, false, true, "DBWIN_BUFFER_READY");
        if (ready == IntPtr.Zero) ready = OpenEvent(0x1F0003, false, "DBWIN_BUFFER_READY");
        IntPtr data = CreateEvent(IntPtr.Zero, false, false, "DBWIN_DATA_READY");
        if (data == IntPtr.Zero) data = OpenEvent(0x1F0003, false, "DBWIN_DATA_READY");
        IntPtr mapping = CreateFileMapping(new IntPtr(-1), IntPtr.Zero, 4, 0, 4096, "DBWIN_BUFFER");
        if (mapping == IntPtr.Zero) mapping = OpenFileMapping(4, false, "DBWIN_BUFFER");
        IntPtr view = MapViewOfFile(mapping, 4, 0, 0, new UIntPtr(4096));

        using (var sw = new StreamWriter(logPath, false, new UTF8Encoding(false)))
        {
            sw.AutoFlush = true;
            DateTime end = DateTime.UtcNow.AddSeconds(seconds);
            while (DateTime.UtcNow < end)
            {
                if (WaitForSingleObject(data, 300) == 0)
                {
                    int pid = Marshal.ReadInt32(view, 0);
                    string msg = Marshal.PtrToStringAnsi(new IntPtr(view.ToInt64() + 4));
                    sw.WriteLine("[" + pid + "] " + msg);
                    SetEvent(ready);
                }
            }
        }

        UnmapViewOfFile(view);
        CloseHandle(mapping);
        CloseHandle(data);
        CloseHandle(ready);
    }
}
'@

Add-Type -TypeDefinition $source
[DbgCapture]::Run($LogPath, $Seconds)
