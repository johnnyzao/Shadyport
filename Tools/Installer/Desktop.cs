using System;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using Microsoft.Win32;

namespace Shadyport
{
    // Shortcuts and the entry in the Windows list of installed apps, for this user only.
    static class Desktop
    {
        const string Key = @"Software\Microsoft\Windows\CurrentVersion\Uninstall\Shadyport";

        // Where the game already is, so that a new installer updates it instead of making a second copy.
        public static string Current()
        {
            using (var key = Registry.CurrentUser.OpenSubKey(Key))
            {
                var root = key == null ? null : key.GetValue("InstallLocation") as string;
                return !string.IsNullOrEmpty(root) && File.Exists(Path.Combine(root, Game.LauncherName)) ? root : null;
            }
        }

        static string[] Shortcuts()
        {
            return new[]
            {
                Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory), "Shadyport.lnk"),
                Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Programs), "Shadyport.lnk")
            };
        }

        static void Link(string path, string target)
        {
            var type = Type.GetTypeFromProgID("WScript.Shell");
            var shell = Activator.CreateInstance(type);
            var link = type.InvokeMember("CreateShortcut", BindingFlags.InvokeMethod, null, shell, new object[] { path });
            Action<string, string> set = (name, value) =>
                link.GetType().InvokeMember(name, BindingFlags.SetProperty, null, link, new object[] { value });
            set("TargetPath", target);
            set("WorkingDirectory", Path.GetDirectoryName(target));
            link.GetType().InvokeMember("Save", BindingFlags.InvokeMethod, null, link, null);
        }

        // Keeps this program next to the game. A newer installer replaces the launcher.
        public static void CopyLauncher(Game game)
        {
            var self = Assembly.GetExecutingAssembly().Location;
            if (self.Equals(game.Launcher, StringComparison.OrdinalIgnoreCase)) return;
            Directory.CreateDirectory(game.Root);
            File.Copy(self, game.Launcher, true);
        }

        public static void Register(Game game, bool newShortcuts)
        {
            if (newShortcuts) foreach (var path in Shortcuts()) Link(path, game.Launcher);
            using (var key = Registry.CurrentUser.CreateSubKey(Key))
            {
                key.SetValue("DisplayName", "Shadyport");
                key.SetValue("DisplayVersion", game.Installed ?? "");
                key.SetValue("DisplayIcon", game.Launcher);
                key.SetValue("InstallLocation", game.Root);
                key.SetValue("UninstallString", "\"" + game.Launcher + "\" --uninstall");
                key.SetValue("NoModify", 1);
                key.SetValue("NoRepair", 1);
            }
        }

        public static void Unregister()
        {
            foreach (var path in Shortcuts()) if (File.Exists(path)) File.Delete(path);
            Registry.CurrentUser.DeleteSubKeyTree(Key, false);
        }

        // A running program cannot delete itself, so the command prompt does it after a short wait.
        public static void DeleteLauncher(Game game)
        {
            if (!File.Exists(game.Launcher)) return;
            var command = "/d /c ping -n 3 127.0.0.1 >nul & del /f /q \"" + game.Launcher + "\" & rd \"" + game.Root + "\"";
            Process.Start(new ProcessStartInfo("cmd.exe", command)
            {
                CreateNoWindow = true, UseShellExecute = false, WorkingDirectory = Path.GetTempPath()
            }).Dispose();
        }
    }
}
