using System;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Controls.Shapes;
using Avalonia.Input;
using Avalonia.Layout;
using Avalonia.Media;

namespace Kerosampler {
    /// <summary>One-octave piano showing which notes the pitch may snap to; click a key to toggle it.</summary>
    sealed class NoteKeyboard : Canvas {
        const double WhiteW = 30, WhiteH = 64, BlackW = 18, BlackH = 38;
        static readonly int[] WhitePcs = { 0, 2, 4, 5, 7, 9, 11 };
        static readonly (int pc, int afterWhite)[] BlackPcs = { (1, 0), (3, 1), (6, 3), (8, 4), (10, 5) };
        static readonly string[] Names = { "C", "D", "E", "F", "G", "A", "B" };

        // Used notes look like a normal piano; unused notes are the same flat grey on both key
        // colours ("grey = off"). Every state pair keeps at least 4.4:1 contrast, and a dark frame
        // separates the keys from light or dark window backgrounds. All colours are opaque.
        const double Pad = 2;
        static readonly IBrush Frame = new SolidColorBrush(Color.Parse("#3C3C3C"));
        static readonly IBrush WhiteOn = new SolidColorBrush(Color.Parse("#FFFFFF"));
        static readonly IBrush BlackOn = new SolidColorBrush(Color.Parse("#111111"));
        static readonly IBrush Off = new SolidColorBrush(Color.Parse("#767676"));
        static readonly IBrush Edge = new SolidColorBrush(Color.Parse("#3C3C3C"));
        static readonly IBrush BlackEdge = new SolidColorBrush(Color.Parse("#000000"));
        static readonly IBrush Label = new SolidColorBrush(Color.Parse("#111111"));

        readonly Border[] keys = new Border[12];
        readonly Ellipse rootMark = new() { Width = 6, Height = 6, IsHitTestVisible = false };
        int mask, root;

        /// <summary>Raised when the user toggles a key (not when Mask is set from code).</summary>
        public event Action? Toggled;

        public NoteKeyboard() {
            Width = WhitePcs.Length * WhiteW + 2 * Pad;
            Height = WhiteH + 2 * Pad;
            Background = Frame;
            HorizontalAlignment = HorizontalAlignment.Left;
            for (int i = 0; i < WhitePcs.Length; i++) {
                var key = NewKey(WhitePcs[i], WhiteW, WhiteH, i * WhiteW);
                key.Child = new TextBlock {
                    Text = Names[i], FontSize = 10, Foreground = Label, IsHitTestVisible = false,
                    HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Bottom,
                    Margin = new Thickness(0, 0, 0, 3),
                };
            }
            foreach (var (pc, after) in BlackPcs) NewKey(pc, BlackW, BlackH, (after + 1) * WhiteW - BlackW / 2).BorderBrush = BlackEdge;
            Children.Add(rootMark);
            Refresh();
        }

        /// <summary>Enabled notes, bit 0 = C ... bit 11 = B.</summary>
        public int Mask { get => mask; set { mask = value & 0xFFF; Refresh(); } }

        /// <summary>The key's tonic, marked with a dot; -1 hides the mark.</summary>
        public int Root { get => root; set { root = value; Refresh(); } }

        Border NewKey(int pc, double w, double h, double x) {
            var key = new Border { Width = w, Height = h, BorderBrush = Edge, BorderThickness = new Thickness(1), Cursor = new Cursor(StandardCursorType.Hand) };
            SetLeft(key, x + Pad);
            SetTop(key, Pad);
            key.PointerPressed += (_, e) => {
                int next = mask ^ (1 << pc);
                if (next == 0) return;              // keep at least one note
                mask = next;
                Refresh();
                Toggled?.Invoke();
                e.Handled = true;
            };
            keys[pc] = key;
            Children.Add(key);
            return key;
        }

        void Refresh() {
            for (int pc = 0; pc < 12; pc++) {
                bool black = Array.IndexOf(WhitePcs, pc) < 0, on = (mask >> pc & 1) != 0;
                keys[pc].Background = on ? (black ? BlackOn : WhiteOn) : Off;
            }
            rootMark.IsVisible = root >= 0;
            if (root < 0) return;
            var k = keys[root];
            SetLeft(rootMark, GetLeft(k) + (k.Width - rootMark.Width) / 2);
            bool blackRoot = Array.IndexOf(WhitePcs, root) < 0;
            SetTop(rootMark, blackRoot ? BlackH - 12 : WhiteH - 26);
            rootMark.Fill = blackRoot ? Brushes.White : Label;
        }
    }
}
