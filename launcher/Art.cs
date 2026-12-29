// Draws the pictures the launcher shows: hero-us.png, hero-p1999.png, icon.png and icon.ico. They are in the
// repository. Run this again only to change them, with .NET Framework's csc or Mono's mcs:
//     mcs -r:System.Drawing.dll launcher/Art.cs -out:Art.exe && mono Art.exe launcher
// Coda (Codex, OpenAI) drew them for the first launchers of OpenMKSF. Vector geometry and procedural grain, nothing
// from the disc.
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;

static class Art {
    static bool Steel;                  // the prototype's look
    static Color Accent { get { return Steel ? Color.FromArgb(255, 205, 102) : Color.FromArgb(87, 255, 69); } }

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
    }

    static void Banner(string file) {
        const float scale = 2.304f;     // twice the size of the launcher's window
        using (var picture = new Bitmap((int)(712*scale), (int)(161*scale), PixelFormat.Format24bppRgb))
        using (var g = Graphics.FromImage(picture)) {
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.Clear(Color.Black);
            g.ScaleTransform(scale, scale);
            g.TranslateTransform(-12, -12);
            Hero(g);
            picture.Save(file, ImageFormat.Png);
        }
    }

    static byte[] Icon(int size, bool steel) {
        Color accent = steel ? Color.FromArgb(255,205,102) : Color.FromArgb(87,255,69);
        using (var bitmap = new Bitmap(size, size, PixelFormat.Format32bppArgb))
        using (var g = Graphics.FromImage(bitmap))
        using (var edge = new Pen(accent, size < 32 ? 6 : 3))
        using (var signal = new SolidBrush(accent))
        using (var badge = new LinearGradientBrush(new Point(0,0), new Point(0,128),
                        steel ? Color.FromArgb(56,53,46) : Color.FromArgb(6,42,13), Color.Black))
        using (var metal = new LinearGradientBrush(new Point(0,31), new Point(0,98),
                        Color.White, steel ? Color.DarkGray : Color.White))
        using (var mark = new GraphicsPath())
        using (var stream = new MemoryStream()) {
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.ScaleTransform(size / 128f, size / 128f);
            var frame = new Point[] { new Point(21,6), new Point(122,6), new Point(122,98),
                new Point(107,116), new Point(6,116), new Point(6,24) };
            g.FillPolygon(badge,frame);
            g.DrawPolygon(edge,frame);
            if (size >= 32) {
                g.FillPolygon(signal,new Point[] { new Point(39,15), new Point(64,22), new Point(89,15),
                    new Point(81,24), new Point(64,30), new Point(47,24) });
                if (!steel) using (var line = new Pen(Color.FromArgb(65,accent),1)) {
                    for (int i = 32; i <= 96; i += 16) {
                        g.DrawLine(line,8,i,120,i);
                        g.DrawLine(line,i,9,i,114);
                    }
                }
            }
            int y = size < 32 ? 22 : 36;
            mark.AddPolygon(new Point[] { new Point(24,y), new Point(48,y), new Point(64,58),
                new Point(80,y), new Point(104,y), new Point(104,99), new Point(82,99),
                new Point(82,65), new Point(64,90), new Point(46,65), new Point(46,99), new Point(24,99) });
            if (!steel) using (var slant = new Matrix(1,0,-.24f,1,16,0)) mark.Transform(slant);
            g.TranslateTransform(0,4);
            g.FillPath(signal,mark);
            g.TranslateTransform(0,-4);
            g.FillPath(metal,mark);
            bitmap.Save(stream,ImageFormat.Png);
            return stream.ToArray();
        }
    }

    static int Main(string[] args) {
        string folder = args.Length == 1 ? args[0] : ".";
        foreach (string target in new string[] { "us", "p1999" }) {
            Steel = target == "p1999";
            Banner(Path.Combine(folder, "hero-" + target + ".png"));
        }
        File.WriteAllBytes(Path.Combine(folder, "icon.png"), Icon(256, false));
        int[] sizes = { 16, 20, 24, 32, 40, 48, 64, 128, 256 };
        using (var output = new BinaryWriter(File.Create(Path.Combine(folder, "icon.ico")))) {
            output.Write((ushort)0);
            output.Write((ushort)1);
            output.Write((ushort)sizes.Length);
            int offset = 6 + 16 * sizes.Length;
            byte[][] images = Array.ConvertAll(sizes, size => Icon(size, false));
            for (int i = 0; i < sizes.Length; ++i) {
                byte side = (byte)(sizes[i] == 256 ? 0 : sizes[i]);
                output.Write(side);
                output.Write(side);
                output.Write((ushort)0);        // no palette, reserved byte
                output.Write((ushort)1);
                output.Write((ushort)32);
                output.Write(images[i].Length);
                output.Write(offset);
                offset += images[i].Length;
            }
            foreach (byte[] image in images) output.Write(image);
        }
        return 0;
    }
}
