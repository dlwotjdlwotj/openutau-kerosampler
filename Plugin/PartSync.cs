using System;
using System.Collections.Generic;
using System.Linq;
using OpenUtau.Core;
using OpenUtau.Core.Ustx;
using Serilog;

namespace Kerosampler {
    /// <summary>
    /// Keeps every note of a part on the same kerosampler settings:
    ///  - editing a kerosampler expression on some notes copies the value to the whole part,
    ///  - notes added to a part (draw, paste, split, ...) or re-lyriced take the part's settings.
    /// Fixes run inside the undo group of the edit that caused them, so one undo reverts both.
    /// Parts can still differ from each other.
    /// </summary>
    public sealed class PartSync : ICmdSubscriber {
        bool busy;

        public void OnNext(UCommand cmd, bool isUndo) {
            if (busy) return;
            if (isUndo) {
                // Undo of an expression edit restores only existing phoneme slots; pad the rest
                // with each note's own value (no command: the value itself does not change).
                if (cmd is ExpCommand ec && ec.Part != null && KeroSettings.Abbrs.Contains(ec.Key)) {
                    SetKeroValueCommand.PadSlots(ec.Part, ec.Key);
                }
                return;
            }
            try {
                busy = true;
                switch (cmd) {
                    case SetKeroValueCommand:
                        break;
                    case SetNoteExpressionCommand c when KeroSettings.Abbrs.Contains(c.Key):
                        Spread(c.Part, c.Key, c.newValue.FirstOrDefault(v => v != null));
                        break;
                    case SetNotesSameExpressionCommand c when KeroSettings.Abbrs.Contains(c.Key):
                        Spread(c.Part, c.Key, c.newValue);
                        break;
                    case SetPhonemeExpressionCommand c when KeroSettings.Abbrs.Contains(c.Key):
                        Spread(c.Part, c.Key, c.newValue);
                        break;
                    case AddNoteCommand c:
                        FillPart(c.Part);
                        break;
                    case ChangeNoteLyricCommand c:
                        FillPart(c.Part);
                        break;
                }
            } catch (Exception e) {
                Log.Error(e, "kerosampler: part sync failed");
            } finally {
                busy = false;
            }
        }

        /// <summary>Gives every note of the part this value (null = back to the default).</summary>
        public static void Spread(UVoicePart? part, string abbr, float? value) {
            var project = DocManager.Inst.Project;
            if (part == null || !project.expressions.TryGetValue(abbr, out var descriptor)) return;
            var off = part.notes.Where(n => !SetKeroValueCommand.Has(n, abbr, value)).ToList();
            if (off.Count > 0) {
                DocManager.Inst.ExecuteCmd(new SetKeroValueCommand(part, off, descriptor, value));
            }
        }

        /// <summary>Notes missing the part's value of an expression get it.</summary>
        static void FillPart(UVoicePart? part) {
            var project = DocManager.Inst.Project;
            if (part == null) return;
            foreach (var abbr in KeroSettings.Abbrs) {
                if (!project.expressions.ContainsKey(abbr)) continue;
                int? value = KeroSettings.PartValue(project, part, abbr);
                if (value != null) Spread(part, abbr, value);
            }
        }
    }

    /// <summary>
    /// Sets one kerosampler expression on notes for every phoneme slot (0..7 and any beyond), so
    /// phonemes a phonemizer adds later (e.g. after a lyric change) already carry the value.
    /// Undoable like any expression edit.
    /// </summary>
    public sealed class SetKeroValueCommand : ExpCommand {
        const int MinSlots = 8;
        readonly UNote[] notes;
        readonly UExpressionDescriptor descriptor;
        readonly float? value;
        readonly List<UExpression>[] old;

        public SetKeroValueCommand(UVoicePart part, IEnumerable<UNote> notes, UExpressionDescriptor descriptor, float? value) : base(part) {
            this.notes = notes.ToArray();
            this.descriptor = descriptor;
            this.value = value;
            Key = descriptor.abbr;
            old = this.notes.Select(n => n.phonemeExpressions.Where(e => e.abbr == Key).ToList()).ToArray();
        }

        public override string ToString() => $"Set kero {Key}";

        public override void Execute() {
            foreach (var note in notes) {
                note.phonemeExpressions.RemoveAll(e => e.abbr == Key);
                if (value == null) continue;
                foreach (int i in Slots(note)) {
                    note.phonemeExpressions.Add(new UExpression(descriptor) { abbr = Key, index = i, value = value.Value });
                }
            }
        }

        public override void Unexecute() {
            for (int k = 0; k < notes.Length; k++) {
                notes[k].phonemeExpressions.RemoveAll(e => e.abbr == Key);
                notes[k].phonemeExpressions.AddRange(old[k]);
            }
        }

        static IEnumerable<int> Slots(UNote note) {
            int last = Math.Max(MinSlots - 1, note.phonemeIndexes?.DefaultIfEmpty(0).Max() ?? 0);
            return Enumerable.Range(0, last + 1);
        }

        /// <summary>Fills empty phoneme slots of notes that carry abbr with the note's slot-0 value.</summary>
        public static void PadSlots(UVoicePart part, string abbr) {
            if (!DocManager.Inst.Project.expressions.TryGetValue(abbr, out var descriptor)) return;
            foreach (var note in part.notes) {
                var exps = note.phonemeExpressions.Where(e => e.abbr == abbr).ToList();
                if (exps.Count == 0) continue;
                float v = (exps.FirstOrDefault(e => e.index == 0) ?? exps[0]).value;
                foreach (int i in Slots(note).Where(i => !exps.Any(e => e.index == i))) {
                    note.phonemeExpressions.Add(new UExpression(descriptor) { abbr = abbr, index = i, value = v });
                }
            }
        }

        /// <summary>True when every phoneme slot of the note has exactly this value (or none, for null).</summary>
        public static bool Has(UNote note, string abbr, float? value) {
            var exps = note.phonemeExpressions.Where(e => e.abbr == abbr).ToList();
            if (value == null) return exps.Count == 0;
            var slots = Slots(note).ToHashSet();
            return slots.All(i => exps.Any(e => e.index == i && Math.Abs(e.value - value.Value) < 0.5f));
        }
    }
}
