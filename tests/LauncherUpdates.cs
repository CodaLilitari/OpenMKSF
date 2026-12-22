// Compiled only by test_launcher_updates.py. No visible UI, network or disc access.
using System;
using System.Diagnostics;
using System.IO;
using System.Threading;
using System.Windows.Forms;

namespace OpenMKSF {
    sealed partial class SetupWindow {
        const string ReleaseTag = "v1.2.3";
        static readonly string Digest = new string('a', 64);
        static readonly string Log = Path.Combine(Launcher.App, "requests.txt");

        // The test process doubles as the child in place of embedded Python.
        static int Respond(string[] args) {
            string script = Path.GetFileName(args[5]);
            string action = String.Join(" ", args, 6, args.Length - 6);
            File.AppendAllText("requests.txt", script + " " + action + "\n");
            if (script == "setup_game.py") return 0;
            if (script != "update_mksf.py") return 10;
            if (File.Exists("fail")) {
                Console.Error.WriteLine("Offline");
                return 1;
            }
            if (action == "--check" || action == "--check --manual") {
                Console.WriteLine("available " + ReleaseTag + " " + Digest);
            } else if (action == "--install " + ReleaseTag + " " + Digest) {
                Console.WriteLine("installed " + ReleaseTag);
            } else return 11;
            return 0;
        }

        static void Require(bool ok, string message) {
            if (!ok) throw new Exception(message);
        }

        static SetupWindow CreateHidden() {
            var window = new SetupWindow();
            // Shown normally creates the child handles before any callback can focus them.
            foreach (Control c in window.Controls) GC.KeepAlive(c.Handle);
            return window;
        }

        void Pump() {
            // With no outer Application.Run loop DoEvents removes the UI synchronization
            // context on exit. Restore it before scheduling the next background worker.
            var context = SynchronizationContext.Current;
            Require(context is WindowsFormsSynchronizationContext, "Missing UI thread");
            var watch = Stopwatch.StartNew();
            while (busy) {
                Require(watch.Elapsed.TotalSeconds < 8, "Worker timeout");
                Application.DoEvents();
                SynchronizationContext.SetSynchronizationContext(context);
                Thread.Sleep(5);
            }
        }

        [STAThread]
        public static int Main(string[] args) {
            try {
                if (args.Length != 0) return Respond(args);
                Application.EnableVisualStyles();
                string fail = Path.Combine(Launcher.App, "fail");
                Directory.CreateDirectory(Path.Combine(Launcher.LocalFolder, "game"));
                File.WriteAllText(Path.Combine(Launcher.LocalFolder, "game", "installed.json"), "{}");
                using (var w = CreateHidden()) {
                    w.BeginSession(null, false, false);
                    w.Pump();
                    Require(File.ReadAllText(Log).Trim() == "setup_game.py", "Opted out launch contacted updater");
                }
                using (var w = CreateHidden()) {
                    w.BeginSession(null, true, false);
                    Require(w.levels.Items.Count == 3 && w.levels.SelectedIndex == 0 && Launcher.Level == null, "Level list");
                    w.levels.SelectedIndex = 2;
                    Require(Launcher.Level == "sewer-2" && w.message.Text.Contains("Sewer 2"), "Level choice");
                    w.levels.SelectedIndex = 0;
                    Require(Launcher.Level == null && !w.message.Text.Contains("Sewer 2"), "Level taken back");
                    w.levels.SelectedIndex = 2;
                    w.Start(null);
                    w.Pump();
                    Require(File.ReadAllText(Log).EndsWith("setup_game.py --level sewer-2\n"), "Level not passed on");
                    Launcher.Level = null;
                }
                using (var w = CreateHidden()) {
                    w.BeginSession(null, true, false);
                    Require(!w.autoChecks.Checked && !w.busy, "Setup should be offline");
                    w.autoChecks.Checked = true;
                    Require(File.Exists(Preference), "Opt-in missing");
                    w.autoChecks.Checked = false;
                    Require(!File.Exists(Preference), "Opt-out failed");
                    w.BeginSession(null, false, true);
                    w.Pump();
                    Require(w.offer != null && w.AcceptButton == w.close && !w.browse.Enabled, "Offer defaults");
                    w.DeclineUpdate();
                    Require(w.offer == null && w.AcceptButton == w.play && w.browse.Enabled, "Decline");
                    Require(!File.ReadAllText(Log).Contains("--install") && !File.Exists(Preference), "Consent");
                    w.autoChecks.Checked = true;
                }
                using (var w = CreateHidden()) {
                    Require(w.autoChecks.Checked, "Remember opt-in");
                    File.WriteAllText(fail, "");
                    w.BeginSession(null, false, false);
                    w.Pump();
                    Require(File.ReadAllText(Log).EndsWith("--check\nsetup_game.py \n"), "Offline fallback");
                    File.Delete(fail);
                }
                using (var w = CreateHidden()) {
                    w.BeginSession(null, false, false);
                    w.Pump();
                    Require(w.offer != null && w.AcceptButton == w.close, "Automatic offer");
                    File.WriteAllText(fail, "");
                    w.InstallUpdate();
                    w.Pump();
                    Require(w.NextLauncher == null && w.message.Text == "Offline" && w.play.Enabled, "Install error");
                    File.Delete(fail);
                    w.CheckForUpdates(true);
                    w.Pump();
                    string title = Launcher.Target == "us" ? "OpenMKSF-US" : "OpenMKSF-Prototype";
                    string folder = Path.Combine(new DirectoryInfo(Launcher.App).Parent.Parent.FullName, title + "-" + ReleaseTag);
                    string expected = Path.Combine(folder, title + ".exe");
                    Directory.CreateDirectory(folder);
                    File.WriteAllText(expected, "placeholder");
                    w.InstallUpdate();
                    w.Pump();
                    Require(w.NextLauncher == expected && w.Result == 0, "Wrong handoff");
                }
                return 0;
            } catch (Exception e) {
                Console.Error.WriteLine(e);
                return 1;
            }
        }
    }
}
