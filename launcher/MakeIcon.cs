// Release build helper. The project insignia is drawn entirely with GDI+.
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;

static class MakeIcon {
    static byte[] Draw(int size, bool steel) {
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
        if (args.Length != 2 || (args[0] != "us" && args[0] != "p1999")) {
            Console.Error.WriteLine("Usage: MakeIcon.exe us|p1999 output.ico");
            return 64;
        }
        int[] sizes = { 16, 20, 24, 32, 40, 48, 64, 128, 256 };
        using (var output = new BinaryWriter(File.Create(args[1]))) {
            output.Write((ushort)0);
            output.Write((ushort)1);
            output.Write((ushort)sizes.Length);
            int offset = 6 + 16 * sizes.Length;
            var images = new byte[sizes.Length][];
            for (int i = 0; i < sizes.Length; ++i) {
                images[i] = Draw(sizes[i], args[0] == "p1999");
                byte dimension = (byte)(sizes[i] == 256 ? 0 : sizes[i]);
                output.Write(dimension);
                output.Write(dimension);
                output.Write((ushort)0);  // no palette, reserved byte
                output.Write((ushort)1);
                output.Write((ushort)32);
                output.Write(images[i].Length);
                output.Write(offset);
                offset += images[i].Length;
            }
            foreach (var image in images) output.Write(image);
        }
        return 0;
    }
}
