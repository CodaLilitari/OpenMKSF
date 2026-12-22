// Update checks are an optional launcher action. Never run them from the player or test modes.
using System;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Text.RegularExpressions;
using System.Windows.Forms;

namespace OpenMKSF {
    sealed class UpdateOffer {
        public readonly string Tag, Digest;
        public readonly bool Exists;
        public string Folder {
            get {
                string title = Launcher.Target == "us" ? "OpenMKSF-US" : "OpenMKSF-Prototype";
                return Path.Combine(new DirectoryInfo(Launcher.App).Parent.Parent.FullName, title + "-" + Tag);
            }
        }

        UpdateOffer(string tag, string digest, bool exists) {
            Tag = tag;
            Digest = digest;
            Exists = exists;
        }

        static string Run(string args, int seconds) {
            var start = Launcher.Script("update_mksf.py", " " + args);
            using (var child = Process.Start(start)) {
                var output = child.StandardOutput.ReadToEndAsync();
                var errors = child.StandardError.ReadToEndAsync();
                if (!child.WaitForExit(seconds * 1000)) {
                    if (!child.HasExited) child.Kill();
                    throw new IOException("Update timed out. Try again later.");
                }
                if (child.ExitCode != 0) {
                    string error = errors.Result.Trim();
                    throw new IOException(error.Length > 0 ? error : "Could not contact the release service.");
                }
                return output.Result.Trim();
            }
        }

        public static UpdateOffer Check(bool manual) {
            string result = Run(manual ? "--check --manual" : "--check", 15);
            if (result == "skip" || result == "none") return null;
            var m = Regex.Match(result, @"\A(available|exists) (v[0-9]+\.[0-9]+\.[0-9]+(?:-preview\.[0-9]+)?)(?: ([a-f0-9]{64}))?\z");
            if (!m.Success || (m.Groups[1].Value == "available") != m.Groups[3].Success)
                throw new IOException("Unexpected update response.");
            return new UpdateOffer(m.Groups[2].Value, m.Groups[3].Value, m.Groups[1].Value == "exists");
        }

        public string Install() {
            if (Exists || Run("--install " + Tag + " " + Digest, 420) != "installed " + Tag)
                throw new IOException("Installation could not be verified.");
            string name = Launcher.Target == "us" ? "OpenMKSF-US.exe" : "OpenMKSF-Prototype.exe";
            string exe = Path.Combine(Folder, name);
            if (!File.Exists(exe)) throw new IOException("The updated launcher is missing.");
            return exe;
        }
    }

    sealed partial class SetupWindow {
        readonly CheckBox autoChecks = new CheckBox();
        readonly MenuButton checkNow = new MenuButton();
        UpdateOffer offer;
        bool playAfterCheck;
        public string NextLauncher { get; private set; }
        static string Preference { get { return Path.Combine(Launcher.LocalFolder, "auto-update.txt"); } }
        static bool HasInstall { get { return File.Exists(Path.Combine(Launcher.LocalFolder, "game", "installed.json")); } }

        void AddUpdateControls() {
            autoChecks.Text = "&AUTOMATIC UPDATE CHECKS";
            autoChecks.Font = Heading(15);
            autoChecks.FlatStyle = FlatStyle.Flat;
            autoChecks.ForeColor = Launcher.Accent;
            autoChecks.BackColor = Color.Transparent;
            autoChecks.Checked = File.Exists(Preference);
            autoChecks.CheckedChanged += SavePreference;
            Place(autoChecks, 40, 417, 322, 25);
            Place(new Label {
                Text = "Check GitHub daily. Ask before downloading.",
                BackColor = Color.Transparent, ForeColor = message.ForeColor, Font = Face(15, false)
            }, 38, 444, 464, 29);
            StyleButton(checkNow, "CHECK &NOW", false);
            Place(checkNow, 517, 422, 180, 44);
            checkNow.Click += delegate { CheckForUpdates(true); };
        }

        void SavePreference(object sender, EventArgs e) {
            try {
                if (autoChecks.Checked) {
                    Directory.CreateDirectory(Launcher.LocalFolder);
                    using (File.Open(Preference, FileMode.OpenOrCreate, FileAccess.Write)) { }
                } else File.Delete(Preference);
            } catch (Exception error) {
                autoChecks.CheckedChanged -= SavePreference;
                autoChecks.Checked = File.Exists(Preference);
                autoChecks.CheckedChanged += SavePreference;
                status.Text = "COULD NOT SAVE UPDATE SETTING";
                message.Text = error.Message;
            }
        }

        void SetControls(bool enabled) {
            autoChecks.Enabled = checkNow.Enabled = enabled;
            image.Enabled = browse.Enabled = close.Enabled = play.Enabled = enabled;
            ShowLevels(enabled);
        }

        public void BeginSession(string disc, bool setup, bool manual) {
            if (manual) CheckForUpdates(true);
            else if (disc != null) Start(disc);
            else if (!setup) {
                if (autoChecks.Checked && HasInstall)
                    CheckForUpdates(false);
                else Start(null);
            }
        }

        // The update helper can only return a version and digest, never a command or destination.
        void RunUpdate(Func<object> work, Action<object> completed) {
            busy = true;
            SetControls(false);
            progress.Style = ProgressBarStyle.Marquee;
            progress.Visible = true;
            var worker = new BackgroundWorker();
            worker.DoWork += delegate(object sender, DoWorkEventArgs e) { e.Result = work(); };
            worker.RunWorkerCompleted += delegate(object sender, RunWorkerCompletedEventArgs e) {
                worker.Dispose();
                busy = false;
                progress.Visible = false;
                SetControls(true);
                if (e.Error != null) {
                    string reason = e.Error.GetBaseException().Message;
                    details.AppendText(Environment.NewLine + reason);
                    if (playAfterCheck) { Start(null); return; }
                    status.ForeColor = Color.FromArgb(255, 122, 96);
                    status.Text = "UPDATE UNAVAILABLE";
                    message.Text = reason;
                    return;
                }
                completed(e.Result);
            };
            worker.RunWorkerAsync();
        }

        void CheckForUpdates(bool manual) {
            if (busy || offer != null) return;
            playAfterCheck = !manual;
            status.ForeColor = Launcher.Accent;
            status.Text = "CHECKING FOR UPDATES";
            message.Text = "Looking for a newer " + Launcher.Edition + " launcher on GitHub.";
            RunUpdate(delegate { return UpdateOffer.Check(manual); }, delegate(object result) {
                var found = result as UpdateOffer;
                if (found == null || found.Exists) {
                    if (playAfterCheck) { Start(null); return; }
                    status.Text = found == null ? "UP TO DATE" : "UPDATE FOLDER EXISTS";
                    message.Text = found == null ? "No newer release for this edition." :
                        "Check the existing folder before installing again. " + found.Folder;
                    if (found != null) details.AppendText(Environment.NewLine + found.Folder);
                    return;
                }
                offer = found;
                status.Text = "UPDATE AVAILABLE    /    " + offer.Tag;
                message.Text = "Download from GitHub and open the new launcher in a separate folder? " +
                               "Your save stays in place. The player may need to rebuild.";
                details.AppendText(Environment.NewLine + offer.Folder + Environment.NewLine + "SHA-256  " + offer.Digest);
                autoChecks.Enabled = checkNow.Enabled = image.Enabled = browse.Enabled = false;
                ShowLevels(false);
                close.Text = manual ? "&BACK" : "&LATER";
                play.Text = "&INSTALL AND OPEN";
                AcceptButton = close;
                close.Focus();
            });
        }

        void ClearOffer() {
            offer = null;
            SetControls(true);
            close.Text = "EXIT";
            play.Text = "SET UP AND &PLAY";
            AcceptButton = play;
        }

        void DeclineUpdate() {
            ClearOffer();
            if (playAfterCheck) Start(null);
            else Ready();
        }

        void InstallUpdate() {
            UpdateOffer approved = offer;
            // Only an unattended check may fail silently. Report any error after consent.
            playAfterCheck = false;
            ClearOffer();
            status.Text = "INSTALLING    /    " + approved.Tag;
            message.Text = "Downloading and verifying the new release. Keep this window open.";
            RunUpdate(delegate { return approved.Install(); }, delegate(object result) {
                NextLauncher = (string)result;
                Result = 0;
                Close();
            });
        }
    }
}
