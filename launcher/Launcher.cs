// Windows x64, .NET Framework 4.8. Define PROTOTYPE for the May 1999 package.
using System;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Reflection;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows.Forms;

[assembly: AssemblyProduct("OpenMKSF")]
[assembly: AssemblyCopyright("Copyright 2026 Andrei Kiralv")]
#if PROTOTYPE
[assembly: AssemblyTitle("OpenMKSF - May 1999 prototype")]
#else
[assembly: AssemblyTitle("OpenMKSF - US retail")]
#endif

namespace OpenMKSF {
    static class Launcher {
#if PROTOTYPE
        public const string Target = "p1999", Edition = "May 1999 prototype";
        public const string Caption = "PROTOTYPE    /    MAY 11, 1999    /    PSX.EXE";
        public static readonly Color Accent = Color.FromArgb(255, 205, 102);
#else
        public const string Target = "us", Edition = "US retail";
        public const string Caption = "US RETAIL    /    JUNE 2000    /    SLUS-00824";
        public static readonly Color Accent = Color.FromArgb(87, 255, 69);
#endif
        public const string Title = "OpenMKSF - " + Edition;
        public const string Home = @"OpenMKSF\" + Target;
        public static readonly string App = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "app");
        public static string Level;     // where new games start in this session, or null
        public static string LocalFolder {
            get {
                string root = Environment.GetEnvironmentVariable("LOCALAPPDATA");
                if (String.IsNullOrEmpty(root)) throw new IOException("Windows local app data folder unavailable.");
                return Path.Combine(root, Home);
            }
        }

        [STAThread]
        public static int Main(string[] args) {
            bool test = Array.IndexOf(args, "--smoke-test") >= 0;
            bool prepare = Array.IndexOf(args, "--setup-only") >= 0;
            bool quiet = test || prepare;
            bool setup = false;
            bool manual = false;
            string disc = null;
            try {
                if (quiet) {
                    var utf8 = new UTF8Encoding(false);
                    Console.SetOut(new StreamWriter(Console.OpenStandardOutput(), utf8) { AutoFlush = true });
                    Console.SetError(new StreamWriter(Console.OpenStandardError(), utf8) { AutoFlush = true });
                }
                for (int i = 0; i < args.Length; ++i) {
                    if (args[i] == "--disc" && i + 1 < args.Length && !args[i + 1].StartsWith("--"))
                        disc = args[++i];
                    else if (args[i] == "--level" && i + 1 < args.Length && Regex.IsMatch(args[i + 1], @"\A[a-z0-9]+(-[a-z0-9]+)*\z"))
                        Level = args[++i];
                    else if (args[i] == "--setup") setup = true;
                    else if (args[i] == "--check-updates") manual = true;
                    else if (args[i] != "--smoke-test" && args[i] != "--setup-only")
                        return Error("Use --setup, --check-updates, --level followed by its name, or --disc followed by its path.", quiet, 64);
                }
                if (manual && args.Length != 1)
                    return Error("Use --check-updates by itself.", quiet, 64);
                string next = null;
                bool created;
                using (var mutex = new Mutex(true, @"Local\OpenMKSF-" + Target, out created)) {
                    if (!created) return Error(Title + " is already running.", quiet, 1);
                    try {
                        if (quiet)
                            return Run(disc, prepare, test, delegate(string line, bool error) {
                                (error ? Console.Error : Console.Out).WriteLine(line);
                            });
                        Application.EnableVisualStyles();
                        Application.SetCompatibleTextRenderingDefault(false);
                        using (var window = new SetupWindow()) {
                            window.Shown += delegate { window.BeginSession(disc, setup, manual); };
                            Application.Run(window);
                            next = window.NextLauncher;
                            if (next == null) return window.Result;
                        }
                    } finally { mutex.ReleaseMutex(); }
                }
                // Release the per-edition lock before the updated launcher acquires it.
                using (Process child = Process.Start(new ProcessStartInfo(next) {
                    WorkingDirectory = Path.GetDirectoryName(next), UseShellExecute = false
                })) { return 0; }
            } catch (Exception e) { return Error(e.Message, quiet, 70); }
        }

        static int Error(string message, bool quiet, int code) {
            if (quiet) Console.Error.WriteLine(message);
            else MessageBox.Show(message, Title, MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return code;
        }

        static string QuotePath(string path) {
            // Windows file names cannot contain quotes. A trailing backslash would escape the closing quote.
            string full = Path.GetFullPath(path.Trim().Trim('"'));
            return "\"" + full + (full.EndsWith("\\") ? "\\" : "") + "\"";
        }

        public static int Run(string disc, bool prepare, bool test, Action<string, bool> log) {
            // Retain the most recent run (including setup failures) next to this edition's save.
            string home = Directory.CreateDirectory(LocalFolder).FullName;
            using (var file = new StreamWriter(Path.Combine(home, "setup.log"), false, new UTF8Encoding(false))) {
                file.AutoFlush = true;
                Action<string, bool> record = delegate(string line, bool error) {
                    lock (file) {
                        // A full disk must not suppress the error that explains why setup stopped.
                        try { file.WriteLine(line); } catch (IOException) { }
                    }
                    log(line, error);
                };
                try { return Execute(disc, prepare, test, record); }
                catch (Exception e) { record(e.Message, true); return 70; }
            }
        }

        internal static ProcessStartInfo Script(string name, string args) {
            string python = Path.Combine(App, "python", "python.exe");
            string script = Path.Combine(App, name);
            string marker = Path.Combine(App, "edition.txt");
            if (!File.Exists(python) || !File.Exists(script) || !File.Exists(marker))
                throw new IOException("Extract the entire ZIP first. Keep the app folder next to the launcher.");
            if (File.ReadAllText(marker).Trim() != Target)
                throw new IOException("The app folder belongs to another edition. Extract each ZIP into its own folder.");
            return new ProcessStartInfo(python, "-I -B -X utf8 -u " + QuotePath(script) + args) {
                WorkingDirectory = App, UseShellExecute = false, CreateNoWindow = true,
                RedirectStandardOutput = true, RedirectStandardError = true,
                StandardOutputEncoding = Encoding.UTF8, StandardErrorEncoding = Encoding.UTF8
            };
        }

        static int Execute(string disc, bool prepare, bool test, Action<string, bool> log) {
            string args = disc == null ? "" : " --disc " + QuotePath(disc);
            if (prepare) args += " --setup-only";
            if (test) args += " --smoke-test";
            if (Level != null) args += " --level " + Level;
            var start = Script("setup_game.py", args);
            using (var child = new Process { StartInfo = start }) {
                child.OutputDataReceived += delegate(object sender, DataReceivedEventArgs e) {
                    if (!String.IsNullOrEmpty(e.Data)) log(e.Data, false);
                };
                child.ErrorDataReceived += delegate(object sender, DataReceivedEventArgs e) {
                    if (!String.IsNullOrEmpty(e.Data)) log(e.Data, true);
                };
                child.Start();
                child.BeginOutputReadLine();
                child.BeginErrorReadLine();
                child.WaitForExit(); // Also drain both streams before returning the exit code.
                return child.ExitCode;
            }
        }
    }

    // The artwork is vector geometry and procedural grain, independent of the disc.
    static class Skin {
        public static readonly bool Steel = Launcher.Target == "p1999";
        public static readonly Color Accent = Launcher.Accent;
        public static readonly Color Ink = Color.FromArgb(5, 9, 8);
        public static readonly Color Light = Color.FromArgb(240, 242, 231);

        static PointF[] Points(params float[] xy) {
            var p = new PointF[xy.Length / 2];
            for (int i = 0; i < p.Length; ++i) p[i] = new PointF(xy[2*i], xy[2*i+1]);
            return p;
        }
        static void Letter(GraphicsPath word, int x, params float[] xy) {
            var p = Points(xy);
            for (int i = 0; i < p.Length; i++) p[i].X += x;
            word.AddPolygon(p);
        }
        static void Wordmark(Graphics g) {
            using (var p = new GraphicsPath()) {
                Letter(p,0, 0,8, 8,0, 38,0, 46,8, 46,52, 38,60, 8,60, 0,52);
                Letter(p,0, 16,13, 30,13, 30,47, 16,47);
                Letter(p,51, 0,0, 38,0, 46,8, 46,33, 38,41, 16,41, 16,60, 0,60);
                Letter(p,51, 16,13, 30,13, 30,28, 16,28);
                Letter(p,102, 0,0, 41,0, 41,13, 16,13, 16,23, 36,23, 36,36, 16,36, 16,47, 41,47, 41,60, 0,60);
                Letter(p,148, 0,0, 15,0, 31,29, 31,0, 46,0, 46,60, 31,60, 15,31, 15,60, 0,60);
                Letter(p,203, 0,0, 17,0, 28,23, 39,0, 56,0, 56,60, 41,60, 41,26, 28,50, 15,26, 15,60, 0,60);
                Letter(p,264, 0,0, 16,0, 16,22, 30,0, 48,0, 29,29, 48,60, 30,60, 16,37, 16,60, 0,60);
                Letter(p,315, 0,8, 8,0, 37,0, 45,8, 45,19, 29,19, 29,13, 16,13, 16,22, 38,26, 45,33,
                       45,52, 37,60, 8,60, 0,52, 0,41, 16,41, 16,47, 29,47, 29,38, 7,34, 0,27);
                Letter(p,365, 0,0, 42,0, 42,13, 16,13, 16,24, 37,24, 37,37, 16,37, 16,60, 0,60);
                float sx = Steel ? .84f : 1.09f, sy = Steel ? 1.18f : 1f, skew = Steel ? 0 : -.42f;
                using (var m = new Matrix(sx, 0, skew, sy, 368 - 203.5f*sx - skew*30, 74 - sy*30)) p.Transform(m);
                using (var edge = new Pen(Color.Black, 5) { LineJoin = LineJoin.Round })
                using (var fill = new LinearGradientBrush(new Point(0,36), new Point(0,112), Color.White, Color.Black)) {
                    if (Steel) fill.InterpolationColors = new ColorBlend {
                        Positions = new float[] { 0,.18f,.46f,.5f,.76f,1 },
                        Colors = new Color[] { Color.DarkGray, Color.White, Color.LightGray, Color.Gray,
                                             Color.Gainsboro, Color.Gray }
                    };
                    else fill.InterpolationColors = new ColorBlend {
                        Positions = new float[] { 0,.7f,1 },
                        Colors = new Color[] { Color.White, Color.White, Color.FromArgb(193,255,194) }
                    };
                    GraphicsState saved = g.Save();
                    g.TranslateTransform(-2, 5);
                    edge.Color = Steel ? Color.FromArgb(105,83,48) : Color.FromArgb(20,175,37);
                    g.DrawPath(edge,p);
                    g.Restore(saved);
                    edge.Color = Color.Black;
                    g.DrawPath(edge,p);
                    g.FillPath(fill,p);
                    if (Steel) {
                        saved = g.Save();
                        g.SetClip(p, CombineMode.Intersect);
                        Grain(g, new Rectangle(190,38,356,76), 2600, 42);
                        g.Restore(saved);
                        edge.Width = 1; edge.Color = Color.FromArgb(175,Color.White);
                        g.DrawPath(edge,p);
                    }
                }
            }
        }

        static void Grain(Graphics g, Rectangle area, int count, int contrast) {
            var rng = new Random(1999);
            using (var pen = new Pen(Color.Black,.6f)) {
                for (int i = 0; i < count; i++) {
                    int x = area.X + rng.Next(area.Width), y = area.Y + rng.Next(area.Height);
                    pen.Color = Color.FromArgb(rng.Next(contrast), (i & 1) == 0 ? Color.Black : Color.White);
                    g.DrawLine(pen,x,y,Math.Min(x + rng.Next(1,18), area.Right),y);
                }
            }
        }

        static void Hero(Graphics g) {
            if (!Steel) {
                using (var grid = new Pen(Color.FromArgb(22,74,26),.8f)) {
                    for (int i = 16; i < 724; i += 32) g.DrawLine(grid,i,12,i,176);
                    for (int j = 16; j < 175; j += 32) g.DrawLine(grid,12,j,724,j);
                    grid.Color = Color.FromArgb(65,161,55);
                    for (int i = 48; i < 724; i += 96) for (int j = 48; j <= 148; j += 96) {
                        g.DrawLine(grid,i-3,j,i+3,j);
                        g.DrawLine(grid,i,j-3,i,j+3);
                    }
                }
            }
            for (int side = -1; side <= 1; side += 2) {
                var state = g.Save();
                g.TranslateTransform(368,0);
                g.ScaleTransform(side,1);
                using (var metal = new LinearGradientBrush(new Point(0,35),new Point(0,112),
                                     Color.FromArgb(231,223,206),Color.FromArgb(83,85,89)))
                using (var neon = new LinearGradientBrush(new Point(241,0),new Point(335,0),
                                     Accent,Color.FromArgb(0,Accent))) {
                    if (Steel) {
                        for (int i = 0; i < 4; ++i) {
                            int y = 52 + i*14, end = 332 - i*24;
                            var wing = Points(182,y+6, end,y-6, end-17,y+7, 182,y+19);
                            g.FillPolygon(metal,wing);
                            g.DrawLine(Pens.White,wing[0],wing[1]);
                            g.DrawLine(Pens.Black,wing[2],wing[3]);
                        }
                        Grain(g,new Rectangle(181,35,156,78),1200,38);
                    } else {
                        for (int i = 0; i < 4; ++i)
                            g.FillRectangle(neon,229,47+16*i,107,10);
                    }
                }
                using (var brush = new SolidBrush(Accent)) {
                    g.FillPolygon(brush, Points(0,23, 25,15, 17,25, 0,32));
                    g.FillRectangle(brush,0,123,320,1);
                }
                g.Restore(state);
            }
            Wordmark(g);
            using (var font = new Font("Consolas",16,FontStyle.Bold,GraphicsUnit.Pixel))
            using (var ink = new SolidBrush(Accent))
            using (var fmt = new StringFormat { Alignment = StringAlignment.Center })
                g.DrawString(Launcher.Caption,font,ink,368,133,fmt);
        }

        public static Bitmap Plate(int w, int h, float scale) {
            var result = new Bitmap(w,h);
            using (var g = Graphics.FromImage(result)) {
                g.ScaleTransform(scale,scale);
                g.SmoothingMode = SmoothingMode.AntiAlias;
                int bottom = (int)Math.Round(h/scale);
                g.Clear(Ink);
                using (var steel = new LinearGradientBrush(new Point(0,0),new Point(0,bottom),
                           Color.FromArgb(56,60,58),Color.FromArgb(25,28,28)))
                    g.FillRectangle(steel,0,0,736,bottom);
                using (var body = new LinearGradientBrush(new Point(0,177), new Point(0,bottom-15),
                           Steel ? Color.FromArgb(31,30,29) : Color.FromArgb(18,31,22),Ink))
                    g.FillRectangle(body,12,180,712,bottom-192);
                Grain(g,new Rectangle(0,0,736,bottom),10000,18);
                using (var rim = new Pen(Color.FromArgb(133,140,125),1)) {
                    g.DrawRectangle(rim,1,1,733,bottom-3);
                    g.DrawRectangle(rim,11,11,713,bottom-23);
                    g.DrawLine(rim,11,179,724,179);
                    rim.Color = Color.FromArgb(70,Accent);
                    g.DrawLine(rim,41,408,695,408);
                    g.DrawLine(rim,303,214,695,214);
                }
                g.FillRectangle(Brushes.Black,12,12,712,161);
                Hero(g);
                using (var stripe = new SolidBrush(Accent)) {
                    for (int i=0;i<4;i++) {
                        int x = 41+i*6;
                        g.FillPolygon(stripe,Points(x,223,x+6,205,x+10,205,x+4,223));
                    }
                }
                g.FillRectangle(Brushes.Black,40,267,506,43);
                using (var rim = new Pen(Color.FromArgb(89,110,91),1))
                    g.DrawRectangle(rim,40,267,506,43);
            }
            return result;
        }
    }

    sealed class MenuButton : Button {
        public bool Primary;
        bool hot, down;
        protected override void OnMouseEnter(EventArgs e) { base.OnMouseEnter(e); hot = true; Invalidate(); }
        protected override void OnMouseLeave(EventArgs e) { base.OnMouseLeave(e); hot = down = false; Invalidate(); }
        protected override void OnMouseDown(MouseEventArgs e) { base.OnMouseDown(e); down = true; Invalidate(); }
        protected override void OnMouseUp(MouseEventArgs e) { base.OnMouseUp(e); down = false; Invalidate(); }
        protected override void OnPaint(PaintEventArgs e) {
            Graphics g = e.Graphics;
            float scale = Font.Size / (Primary ? 20f : 16f);
            int w = (int)Math.Round(Width/scale), h = (int)Math.Round(Height/scale);
            g.Clear(Skin.Ink);
            var state = g.Save();
            g.ScaleTransform(scale,scale);
            Color top = Primary && Enabled ? Skin.Accent : Color.FromArgb(64,70,67);
            Color low = Primary && Enabled ? (Skin.Steel ? Color.FromArgb(191,127,32) : Color.FromArgb(41,163,55))
                                : Color.FromArgb(21,24,23);
            if (hot && Enabled) top = ControlPaint.Light(top);
            using (var metal = new LinearGradientBrush(new Point(0,2),new Point(0,h-2),down ? low : top,down ? top : low))
            using (var edge = new Pen((Primary || hot) && Enabled ? Skin.Accent : Color.FromArgb(112,119,113))) {
                g.FillRectangle(metal,2,2,w-4,h-4);
                g.DrawRectangle(edge,1,1,w-3,h-3);
                g.DrawLine(Pens.Black,3,h-3,w-3,h-3);
                edge.Color = Color.FromArgb(98,Color.White);
                g.DrawLine(edge,3,3,w-3,3);
                if (Primary) {
                    using (var mark = new SolidBrush(Color.FromArgb(94,Color.Black)))
                        for (int x = w-42; x < w-16; x += 10)
                            g.FillPolygon(mark,new Point[]{new Point(x,13),new Point(x+5,13),
                                new Point(x+12,h/2),new Point(x+5,h-13),new Point(x,h-13),new Point(x+7,h/2)});
                }
                if (Focused) {
                    edge.Color = Primary ? Color.Black : Skin.Light;
                    edge.DashStyle = DashStyle.Dot;
                    g.DrawRectangle(edge,5,5,w-11,h-11);
                }
            }
            g.Restore(state);
            var bounds = ClientRectangle;
            if (Primary) bounds.Width -= (int)(22*scale);
            if (down) bounds.Y += (int)scale;
            TextRenderer.DrawText(g,Text,Font,bounds,!Enabled ? Color.Silver : Primary ? Skin.Ink : Skin.Light,
                TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter |
                (ShowKeyboardCues ? 0 : TextFormatFlags.HidePrefix));
        }
    }

    // One line of app\levels.txt: a name for --level, a tab, and a title.
    sealed class Level {
        public readonly string Name, Title;
        Level(string[] line) { Name = line[0]; Title = line[1]; }
        public override string ToString() { return Title; }
        public static Level[] All() {
            string file = Path.Combine(Launcher.App, "levels.txt");
            return File.Exists(file) ? Array.ConvertAll(File.ReadAllLines(file, Encoding.UTF8),
                                                        line => new Level(line.Split('\t'))) : new Level[0];
        }
    }

    // A drop-down list in the window's colors. Windows draws the frame and the arrow its own way otherwise.
    sealed class LevelList : ComboBox {
        public LevelList() {
            DropDownStyle = ComboBoxStyle.DropDownList;
            DrawMode = DrawMode.OwnerDrawFixed;
            FlatStyle = FlatStyle.Flat;
            BackColor = Color.Black;
        }
        protected override void OnDrawItem(DrawItemEventArgs e) {
            bool hot = (e.State & DrawItemState.Selected) != 0 && (e.State & DrawItemState.ComboBoxEdit) == 0;
            using (var back = new SolidBrush(hot ? Skin.Accent : Color.Black)) e.Graphics.FillRectangle(back, e.Bounds);
            if (e.Index < 0) return;
            TextRenderer.DrawText(e.Graphics, Items[e.Index].ToString(), Font, e.Bounds,
                hot ? Skin.Ink : e.Index == 0 ? Skin.Accent : Skin.Light, TextFormatFlags.Left |
                TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix | TextFormatFlags.EndEllipsis);
        }
        protected override void WndProc(ref Message m) {
            base.WndProc(ref m);
            if (m.Msg == 0x000F) { using (Graphics g = CreateGraphics()) Finish(g); }                  // WM_PAINT
            else if (m.Msg == 0x0318) { using (Graphics g = Graphics.FromHdc(m.WParam)) Finish(g); }  // WM_PRINTCLIENT
        }
        void Finish(Graphics g) {
            int w = Height, x = Width - w, mid = x + w/2, y = Height/2, a = Math.Max(4, Height/6);
            g.FillRectangle(Brushes.Black, 0, 0, x, Height);    // Windows leaves the field white when it prints a list
            TextRenderer.DrawText(g, Text, Font, new Rectangle(a/2, 0, x - a/2, Height), SelectedIndex > 0 ? Skin.Light : Skin.Accent,
                TextFormatFlags.Left | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix | TextFormatFlags.EndEllipsis);
            using (var metal = new LinearGradientBrush(new Point(0,0), new Point(0,Height),
                                   Color.FromArgb(64,70,67), Color.FromArgb(21,24,23)))
                g.FillRectangle(metal, x, 0, w, Height);
            using (var arrow = new SolidBrush(Skin.Accent))
                g.FillPolygon(arrow, new Point[] { new Point(mid-a,y-a/2), new Point(mid+a,y-a/2), new Point(mid,y+a-a/2) });
            using (var rim = new Pen(Focused ? Skin.Accent : Color.FromArgb(89,110,91))) {
                g.DrawRectangle(rim, 0, 0, Width-1, Height-1);
                g.DrawLine(rim, x, 0, x, Height);
            }
        }
    }

    sealed partial class SetupWindow : Form {
        readonly TextBox image = new TextBox();
        readonly LevelList levels = new LevelList();
        readonly MenuButton browse = new MenuButton(), play = new MenuButton(), close = new MenuButton();
        readonly Label status = new Label(), message = new Label();
        readonly TextBox details = new TextBox();
        readonly ProgressBar progress = new ProgressBar();
        readonly MenuButton toggle = new MenuButton();
        readonly float scale;
        Bitmap plate;
        bool busy;
        string lastError, lastLine;
        public int Result { get; private set; }

        int S(int value) { return (int)Math.Round(value * scale); }
        void Place(Control c, int x, int y, int w, int h) {
            c.SetBounds(S(x), S(y), S(w), S(h));
            Controls.Add(c);
        }
        Font Face(int size, bool bold) {
            return new Font("Segoe UI", S(size), bold ? FontStyle.Bold : FontStyle.Regular, GraphicsUnit.Pixel);
        }
        Font Heading(int size) {
            return new Font("Arial",S(size),FontStyle.Bold | (Skin.Steel ? FontStyle.Regular : FontStyle.Italic),
                            GraphicsUnit.Pixel);
        }
        void StyleButton(MenuButton b, string title, bool primary) {
            b.Text = title;
            b.Primary = primary;
            b.FlatStyle = FlatStyle.Flat;
            b.UseVisualStyleBackColor = false;
            b.Font = Heading(primary ? 20 : 16);
            b.Cursor = Cursors.Hand;
        }
        void Fit() {
            var area = Screen.FromControl(this).WorkingArea;
            int full = S(details.Visible ? 720 : 568);
            int height = Math.Min(full,area.Height-S(12));
            AutoScrollMinSize = new Size(S(736),full);
            ClientSize = new Size(Math.Min(S(736) + (height < full ? SystemInformation.VerticalScrollBarWidth : 0),
                                           area.Width - S(12)), height);
            var old = plate;
            plate = Skin.Plate(S(736),full,scale);
            if (old != null) old.Dispose();
            if (Visible && Bottom > area.Bottom) Top = Math.Max(area.Top,area.Bottom-Height);
            Invalidate(true);
        }
        protected override void OnPaintBackground(PaintEventArgs e) {
            base.OnPaintBackground(e);
            if (plate != null) e.Graphics.DrawImageUnscaled(plate, AutoScrollPosition);
        }
        protected override void Dispose(bool disposing) {
            if (disposing && plate != null) { plate.Dispose(); plate = null; }
            base.Dispose(disposing);
        }

        public SetupWindow() {
            Text = Launcher.Title;
            Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);
            MaximizeBox = false;
            AutoScaleMode = AutoScaleMode.None;
            StartPosition = FormStartPosition.CenterScreen;
            FormBorderStyle = FormBorderStyle.None;
            AutoScroll = true;
            DoubleBuffered = true;
            BackColor = Skin.Ink;
            ForeColor = Skin.Light;
            using (var g = CreateGraphics()) scale = g.DpiX / 96f;
            Font = Face(16, false);
            SuspendLayout();

            // The title art doubles as the window's drag handle.
            Point grab = Point.Empty;
            MouseDown += delegate(object sender,MouseEventArgs e) {
                if (e.Button == MouseButtons.Left && e.Y < S(178)) { grab = e.Location; Capture = true; }
            };
            MouseMove += delegate(object sender,MouseEventArgs e) {
                if (Capture && grab != Point.Empty && e.Button == MouseButtons.Left)
                    Location = new Point(Left + e.X - grab.X, Top + e.Y - grab.Y);
            };
            MouseUp += delegate { grab = Point.Empty; Capture = false; };
            var min = new MenuButton { AccessibleName = "Minimize", TabStop = false };
            var quit = new MenuButton { AccessibleName = "Close", TabStop = false };
            StyleButton(min, "-", false);
            StyleButton(quit, "X", false);
            Place(min,655,17,30,24);
            Place(quit,688,17,30,24);
            min.Click += delegate { WindowState = FormWindowState.Minimized; };
            quit.Click += delegate { Close(); };
            Place(new Label { Text = "SELECT DISC IMAGE", Font = Heading(21), BackColor = Color.Transparent },
                  74, 201, 255, 29);
            Place(new Label { Text = "Drop your .bin file or single-image .cue here, or browse to select it.",
                              BackColor = Color.Transparent }, 38, 232, 659, 27);
            image.BorderStyle = BorderStyle.None;
            image.BackColor = Color.Black;
            image.ForeColor = Skin.Light;
            image.AccessibleName = "Disc image path";
            Place(image, 53, 278, 480, 23);
            StyleButton(browse, "&BROWSE...", false);
            Place(browse, 557, 265, 140, 47);
            browse.Click += Choose;
            AllowDrop = true;
            DragEnter += delegate(object sender, DragEventArgs e) {
                if (!busy && offer == null && e.Data.GetDataPresent(DataFormats.FileDrop)) e.Effect = DragDropEffects.Copy;
            };
            DragDrop += delegate(object sender, DragEventArgs e) {
                var files = e.Data.GetData(DataFormats.FileDrop) as string[];
                if (!busy && offer == null && files != null && files.Length == 1) image.Text = files[0];
            };
            status.Font = Heading(16);
            status.AutoEllipsis = message.AutoEllipsis = true;
            status.UseMnemonic = message.UseMnemonic = false;
            status.BackColor = message.BackColor = Color.Transparent;
            message.ForeColor = Color.FromArgb(201, 208, 202);
            AddLevelSelect();
            Place(status, 38, 328, 656, 24);
            Place(message, 38, 351, 659, 48);
            progress.Style = ProgressBarStyle.Marquee;
            progress.Visible = false;
            Place(progress, 40, 405, 656, 6);
            AddUpdateControls();
            StyleButton(toggle, "&DETAILS", false);
            toggle.Click += delegate {
                details.Visible = !details.Visible;
                toggle.Text = details.Visible ? "HIDE &DETAILS" : "&DETAILS";
                Fit();
            };
            Place(toggle, 39, 491, 151, 48);
            StyleButton(close, "EXIT", false);
            Place(close, 199, 491, 138, 48);
            close.Click += delegate { if (offer != null) DeclineUpdate(); else Close(); };
            StyleButton(play, "SET UP AND &PLAY", true);
            Place(play, 349, 489, 348, 52);
            play.Click += delegate(object sender, EventArgs e) {
                if (offer != null) { InstallUpdate(); return; }
                if (String.IsNullOrWhiteSpace(image.Text) && HasInstall) { Start(null); return; }
                if (String.IsNullOrWhiteSpace(image.Text)) Choose(sender, e);
                if (!String.IsNullOrWhiteSpace(image.Text)) Start(image.Text);
            };
            AcceptButton = play;
            CancelButton = close;
            details.Visible = false;
            details.ReadOnly = details.Multiline = true;
            details.ScrollBars = ScrollBars.Vertical;
            details.AccessibleName = "Setup details";
            details.BackColor = Color.Black;
            details.ForeColor = Skin.Light;
            details.BorderStyle = BorderStyle.FixedSingle;
            Place(details, 40, 563, 656, 125);
            Fit();
            Ready();
            ResumeLayout();
        }


        // Beside the status line, once the game is installed. The first entry leaves new games as they are.
        void AddLevelSelect() {
            levels.Font = Face(15, false);
            levels.ItemHeight = S(20);
            levels.MaxDropDownItems = 20;
            levels.AccessibleName = "Level select";
            levels.Items.Add("LEVEL SELECT");
            levels.Items.AddRange(Level.All());
            levels.SelectedIndex = Math.Max(0, Array.FindIndex(Level.All(), l => l.Name == Launcher.Level) + 1);
            levels.SelectedIndexChanged += delegate {
                var chosen = levels.SelectedItem as Level;
                Launcher.Level = chosen == null ? null : chosen.Name;
                Ready();
            };
            Place(levels, 437, 324, 260, 28);
        }

        void ShowLevels(bool on) {
            on = on && HasInstall && offer == null && levels.Items.Count > 1;
            levels.Visible = on;
            status.Width = S(on ? 390 : 656);
        }

        void Choose(object sender, EventArgs e) {
            using (var picker = new OpenFileDialog {
                Filter = "Disc images (*.bin, *.cue)|*.bin;*.cue", CheckFileExists = true,
                RestoreDirectory = true, Title = "Select your " + Launcher.Edition + " image"
            }) {
                if (picker.ShowDialog(this) == DialogResult.OK) image.Text = picker.FileName;
            }
        }

        void Ready() {
            details.Text = "OpenMKSF keeps a private copy in %LOCALAPPDATA%\\" + Launcher.Home +
                           ". Launch with --setup to select a new image.";
            if (File.Exists(Path.Combine(Launcher.App, "version.txt")))
                details.AppendText(Environment.NewLine + "Launcher " + File.ReadAllText(Path.Combine(Launcher.App, "version.txt")).Trim());
            status.ForeColor = Launcher.Accent;
            status.Text = HasInstall ? "INSTALLED    /    " + Launcher.Edition : "ONE-TIME SETUP";
            message.Text = HasInstall ? "Leave the path blank to play your installed copy, or choose a new image to rebuild. Your save stays in place." :
                "Allow about 650 MB for this edition. OpenMKSF verifies and copies your image, then builds the game on this PC. Nothing is uploaded.";
            ShowLevels(true);
            if (HasInstall && levels.SelectedIndex > 0)
                message.Text = "New games start at " + levels.SelectedItem + " until you close the game. " +
                               (Skin.Steel ? "Press Start on the title screen and pick an agent." : "Choose start game on the title screen.");
            image.Focus();
        }

        void Report(string line, bool error) {
            if (!error && line == "PLAYING") { Hide(); return; }
            if (error) lastError = line;
            lastLine = line;
            message.Text = line;
            string[] fields = line.Split(' ');
            int count, total;
            if (fields.Length >= 5 && fields[0] == "Compiling" && fields[2] == "of" &&
                Int32.TryParse(fields[1], out count) && Int32.TryParse(fields[3], out total) &&
                total > 0 && count >= 0 && count <= total) {
                progress.Style = ProgressBarStyle.Continuous;
                progress.Maximum = total;
                progress.Value = count;
            } else {
                progress.Style = ProgressBarStyle.Marquee;
            }
            if (details.TextLength > 64000) details.Clear();
            details.AppendText(line + Environment.NewLine);
        }

        void Preparing(string disc) {
            lastError = lastLine = null;
            details.Text = @"Log saved to %LOCALAPPDATA%\" + Launcher.Home + @"\setup.log" + Environment.NewLine;
            if (disc != null) image.Text = disc;
            SetControls(false);
            progress.Visible = true;
            progress.Style = ProgressBarStyle.Marquee;
            status.ForeColor = Launcher.Accent;
            status.Text = "Preparing " + Launcher.Edition;
            message.Text = "Checking setup. The first build may take a few minutes.";
        }

        void Finished(Exception error, string disc) {
            SetControls(true);
            progress.Visible = false;
            if (Result == 10 && disc == null) { Result = 0; Ready(); return; }
            if (error != null) Report(error.Message, true);
            status.ForeColor = Color.FromArgb(255, 122, 96);
            status.Text = "Could not start " + Launcher.Edition;
            message.Text = lastError ?? lastLine ?? "Check your disc image and try again.";
            play.Text = "&TRY AGAIN";
            image.Focus();
        }

        public void Start(string disc) {
            if (busy) return;
            busy = true;
            Preparing(disc);
            var worker = new BackgroundWorker();
            worker.DoWork += delegate(object sender, DoWorkEventArgs e) {
                e.Result = Launcher.Run(disc, false, false, delegate(string line, bool error) {
                    Invoke(new Action<string, bool>(Report), line, error);
                });
            };
            worker.RunWorkerCompleted += delegate(object sender, RunWorkerCompletedEventArgs e) {
                busy = false;
                worker.Dispose();
                Result = e.Error == null ? (int)e.Result : 70;
                if (Result == 0) { Close(); return; }
                if (!Visible) Show();
                Finished(e.Error, disc);
            };
            worker.RunWorkerAsync();
        }

        protected override void OnFormClosing(FormClosingEventArgs e) {
            if (busy && e.CloseReason == CloseReason.UserClosing) {
                e.Cancel = true;
                status.Text = "Wait for the current operation to finish before closing.";
            }
            base.OnFormClosing(e);
        }
    }
}
