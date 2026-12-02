using System;
using System.Linq;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Controls.Primitives;
using Avalonia.Layout;
using Avalonia.Media;
using OpenUtau.Core;
using OpenUtau.Core.Ustx;
using Serilog;

namespace Kerosampler {
    /// <summary>Kero settings for the part open in the piano roll; applies to all its notes.</summary>
    sealed class SettingsWindow : Window {
        static SettingsWindow? current;
        static readonly string[] KeyNames = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        static readonly string[] ScaleNames = { "Major", "Minor (natural)", "Chromatic (any key)", "Custom" };

        readonly UVoicePart part;
        readonly Slider amount, retune;
        const int Chromatic = 2, Custom = 3;
        readonly ComboBox key, scale;
        readonly NoteKeyboard notes = new();
        bool loading;
        readonly TextBlock status;

        public static void Open(UVoicePart? part, Window? owner) {
            if (part == null) {
                MessageBox(owner, "Open a part in the piano roll first.");
                return;
            }
            current?.Close();
            current = new SettingsWindow(part);
            if (owner != null) current.Show(owner); else current.Show();
        }

        SettingsWindow(UVoicePart part) {
            this.part = part;
            Title = "Kero Settings";
            Width = 380;
            SizeToContent = SizeToContent.Height;
            CanResize = false;
            WindowStartupLocation = WindowStartupLocation.CenterOwner;

            var s = KeroSettings.Of(DocManager.Inst.Project, part);
            amount = NewSlider(0, 100, s.Amount, 1);
            retune = NewSlider(0, 200, s.RetuneMs, 5);
            key = new ComboBox { ItemsSource = KeyNames, HorizontalAlignment = HorizontalAlignment.Stretch };
            scale = new ComboBox { ItemsSource = ScaleNames, HorizontalAlignment = HorizontalAlignment.Stretch };
            key.SelectionChanged += (_, _) => SyncKeyboard();
            scale.SelectionChanged += (_, _) => SyncKeyboard();
            notes.Toggled += () => { loading = true; scale.SelectedIndex = Custom; loading = false; SyncKeyboard(); };
            ToolTip.SetTip(notes, "Notes the pitch can snap to. Click a key to add or remove it.");

            var grid = new Grid {
                ColumnDefinitions = new ColumnDefinitions("110,*,44"),
                RowDefinitions = new RowDefinitions("Auto,Auto,Auto,Auto,Auto"),
                Margin = new Thickness(0, 8),
            };
            AddRow(grid, 0, "Amount", amount, ValueLabel(amount, ""));
            var detect = new Button { Content = "Auto", Padding = new Thickness(6, 2), HorizontalAlignment = HorizontalAlignment.Right };
            ToolTip.SetTip(detect, "Detect the key and scale from this part's notes");
            detect.Click += (_, _) => DetectKey();
            AddRow(grid, 1, "Key", key, detect);
            AddRow(grid, 2, "Scale", scale, null);
            AddRow(grid, 3, "Notes", notes, null);
            Grid.SetColumnSpan(notes, 2);
            AddRow(grid, 4, "Retune Speed", retune, ValueLabel(retune, "ms"));
            Load(s);

            status = new TextBlock { Opacity = 0.7, TextWrapping = TextWrapping.Wrap, Margin = new Thickness(0, 4, 0, 8) };
            UpdateStatus("Applies to every note in this part, including notes added later.");

            var apply = new Button { Content = "Apply to part", IsDefault = true };
            apply.Click += (_, _) => Apply();
            var reset = new Button { Content = "Reset" };
            reset.Click += (_, _) => Load(KeroSettings.Default);
            var close = new Button { Content = "Close", IsCancel = true };
            close.Click += (_, _) => Close();

            Content = new StackPanel {
                Margin = new Thickness(16),
                Children = {
                    new TextBlock { Text = $"Part: {(string.IsNullOrEmpty(part.name) ? "(unnamed)" : part.name)}", FontWeight = FontWeight.SemiBold },
                    grid,
                    status,
                    new StackPanel {
                        Orientation = Orientation.Horizontal,
                        HorizontalAlignment = HorizontalAlignment.Right,
                        Spacing = 8,
                        Children = { reset, apply, close },
                    },
                },
            };
            Closed += (_, _) => { if (current == this) current = null; };
        }

        void Load(KeroSettings s) {
            loading = true;
            amount.Value = s.Amount;
            key.SelectedIndex = s.Key;
            scale.SelectedIndex = s.Mask != 0 ? Custom : s.Scale;
            notes.Mask = s.Mask != 0 ? s.Mask : KeroSettings.ScaleMask(s.Key, s.Scale);
            retune.Value = s.RetuneMs;
            loading = false;
            SyncKeyboard();
        }

        /// <summary>Keeps the piano in step with key and scale; a custom note set has no key.</summary>
        void SyncKeyboard() {
            if (loading) return;
            int sc = scale.SelectedIndex;
            key.IsEnabled = sc != Chromatic && sc != Custom;
            if (sc != Custom) notes.Mask = KeroSettings.ScaleMask(Math.Max(0, key.SelectedIndex), sc);
            notes.Root = key.IsEnabled ? Math.Max(0, key.SelectedIndex) : -1;
        }

        void DetectKey() {
            var found = KeyDetect.Detect(part);
            if (found == null) {
                UpdateStatus("This part has no notes to detect a key from.");
                return;
            }
            var (k, sc, inside) = found.Value;
            key.SelectedIndex = k;
            scale.SelectedIndex = sc;
            UpdateStatus($"Detected: {KeyNames[k]} {(sc == 0 ? "major" : "minor")} ({inside:P0} of note time is in this scale). " +
                "Press 'Apply to part' to use it.");
        }

        void Apply() {
            var docManager = DocManager.Inst;
            var project = docManager.Project;
            if (!project.parts.Contains(part)) {
                UpdateStatus("This part is no longer in the project. Close and reopen this window.");
                return;
            }
            bool custom = scale.SelectedIndex == Custom;
            var s = new KeroSettings((int)amount.Value, Math.Max(0, key.SelectedIndex),
                custom ? Chromatic : Math.Max(0, scale.SelectedIndex), (int)retune.Value, custom ? notes.Mask : 0);
            try {
                docManager.StartUndoGroup("command.batch.note", true);
                KeroSettings.RestorePitd(project);
                KeroSettings.EnsureRegistered(project, docManager);
                foreach (var (abbr, value) in s.Values()) {
                    PartSync.Spread(part, abbr, value);
                }
                docManager.EndUndoGroup();
                UpdateStatus($"Applied to {part.notes.Count} notes. Only changed notes are re-rendered.");
            } catch (Exception e) {
                Log.Error(e, "kerosampler: apply failed");
                UpdateStatus("Could not apply: " + e.Message);
            }
        }

        void UpdateStatus(string text) => status.Text = text;

        static Slider NewSlider(double min, double max, double value, double step) => new() {
            Minimum = min, Maximum = max, Value = value,
            TickFrequency = step, IsSnapToTickEnabled = true,
            VerticalAlignment = VerticalAlignment.Center,
        };

        static TextBlock ValueLabel(Slider slider, string unit) {
            var label = new TextBlock { VerticalAlignment = VerticalAlignment.Center, HorizontalAlignment = HorizontalAlignment.Right };
            void Refresh() => label.Text = $"{(int)slider.Value}{unit}";
            slider.PropertyChanged += (_, e) => { if (e.Property == RangeBase.ValueProperty) Refresh(); };
            Refresh();
            return label;
        }

        static void AddRow(Grid grid, int row, string title, Control control, Control? value) {
            var label = new TextBlock { Text = title, VerticalAlignment = VerticalAlignment.Center };
            Grid.SetRow(label, row);
            Grid.SetRow(control, row);
            Grid.SetColumn(control, 1);
            control.Margin = new Thickness(0, 4);
            grid.Children.Add(label);
            grid.Children.Add(control);
            if (value != null) {
                Grid.SetRow(value, row);
                Grid.SetColumn(value, 2);
                grid.Children.Add(value);
            }
        }

        static void MessageBox(Window? owner, string text) {
            var ok = new Button { Content = "OK", HorizontalAlignment = HorizontalAlignment.Right };
            var box = new Window {
                Title = "Kero Settings", Width = 300, SizeToContent = SizeToContent.Height, CanResize = false,
                WindowStartupLocation = WindowStartupLocation.CenterOwner,
                Content = new StackPanel { Margin = new Thickness(16), Spacing = 12, Children = { new TextBlock { Text = text, TextWrapping = TextWrapping.Wrap }, ok } },
            };
            ok.Click += (_, _) => box.Close();
            if (owner != null) box.Show(owner); else box.Show();
        }
    }
}
