Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public class W {
  public delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr l);
  [DllImport("user32.dll")] public static extern int GetWindowTextLength(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  public static List<string> Found = new List<string>();
  public static int Close(string needle) {
    int n = 0;
    EnumWindows(delegate(IntPtr h, IntPtr l) {
      int len = GetWindowTextLength(h);
      if (len > 0) {
        StringBuilder sb = new StringBuilder(len + 2);
        GetWindowText(h, sb, sb.Capacity);
        string t = sb.ToString();
        if (t.IndexOf(needle, StringComparison.OrdinalIgnoreCase) >= 0) {
          Found.Add(t);
          PostMessage(h, 0x0010, IntPtr.Zero, IntPtr.Zero);
          n++;
        }
      }
      return true;
    }, IntPtr.Zero);
    return n;
  }
}
"@

$n = [W]::Close("Preview [NetMode")
Write-Output ("closed_count=" + $n)
foreach ($t in [W]::Found) { Write-Output ("title=" + $t) }
