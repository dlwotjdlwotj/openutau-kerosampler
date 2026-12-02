using System;
using System.Collections.Generic;
using System.Linq;
using OpenUtau.Core;
using OpenUtau.Core.Ustx;

namespace Kerosampler {
    /// <summary>
    /// The kerosampler resampler's parameters, carried as note expressions (resampler flags).
    /// Abbreviations and defaults match kerosampler.yaml and the resampler's own defaults.
    /// </summary>
    public sealed record KeroSettings(int Amount, int Key, int Scale, int RetuneMs, int Mask) {
        public const string AmountAbbr = "aamt", KeyAbbr = "akey", ScaleAbbr = "ascl", RetuneAbbr = "artn", MaskAbbr = "amsk";
        public static readonly KeroSettings Default = new(100, 0, 2, 0, 0);

        public static readonly UExpressionDescriptor[] Descriptors = {
            new("kero amount", AmountAbbr, 0, 100, 100, "Ta", skipOutputIfDefault: true),
            new("kero key (0=C ... 11=B)", KeyAbbr, 0, 11, 0, "Tk", skipOutputIfDefault: true),
            new("kero scale (0=major 1=minor 2=chromatic)", ScaleAbbr, 0, 2, 2, "Ts", skipOutputIfDefault: true),
            new("kero retune speed (ms)", RetuneAbbr, 0, 200, 0, "Tr", skipOutputIfDefault: true),
            new("kero custom notes (bit mask, 0 = key/scale)", MaskAbbr, 0, 4095, 0, "Tm", skipOutputIfDefault: true),
        };

        public static readonly HashSet<string> Abbrs = Descriptors.Select(d => d.abbr).ToHashSet();

        public IEnumerable<(string abbr, int value)> Values() {
            yield return (AmountAbbr, Amount);
            yield return (KeyAbbr, Key);
            yield return (ScaleAbbr, Scale);
            yield return (RetuneAbbr, RetuneMs);
            yield return (MaskAbbr, Mask);
        }

        /// <summary>The part's settings: the value most of its notes carry, else the default.</summary>
        public static KeroSettings Of(UProject project, UVoicePart part) {
            int Get(string abbr, int fallback) => PartValue(project, part, abbr) ?? fallback;
            var d = Default;
            return new(Get(AmountAbbr, d.Amount), Get(KeyAbbr, d.Key), Get(ScaleAbbr, d.Scale),
                Get(RetuneAbbr, d.RetuneMs), Get(MaskAbbr, d.Mask));
        }

        static readonly int[][] ScaleSteps = { new[] { 0, 2, 4, 5, 7, 9, 11 }, new[] { 0, 2, 3, 5, 7, 8, 10 } };

        /// <summary>Notes a key and scale allow, as the resampler's 12-bit mask (bit 0 = C).</summary>
        public static int ScaleMask(int key, int scale) {
            if (scale >= ScaleSteps.Length) return 0xFFF;
            int bits = 0;
            foreach (int step in ScaleSteps[scale]) bits |= 1 << ((key + step) % 12);
            return bits;
        }

        /// <summary>Most common explicit value of an expression among the part's notes; null if none has one.</summary>
        public static int? PartValue(UProject project, UVoicePart part, string abbr) {
            return part.notes
                .SelectMany(n => n.phonemeExpressions.Where(e => e.descriptor?.abbr == abbr).Select(e => (int)Math.Round(e.value)))
                .GroupBy(v => v)
                .OrderByDescending(g => g.Count())
                .Select(g => (int?)g.Key)
                .FirstOrDefault();
        }

        /// <summary>
        /// Version 2.0 tuned the pitch line and kept the user's own PITD in an "apit" curve: put it
        /// back on PITD in every part. EnsureRegistered then drops "apit", so this runs once.
        /// </summary>
        public static void RestorePitd(UProject project) {
            if (!project.expressions.ContainsKey("apit")) return;
            string pitdAbbr = OpenUtau.Core.Format.Ustx.PITD;
            foreach (var p in project.parts.OfType<UVoicePart>()) {
                var input = p.curves.FirstOrDefault(c => c.abbr == "apit");
                if (input == null) continue;
                var pitd = p.curves.FirstOrDefault(c => c.abbr == pitdAbbr);
                DocManager.Inst.ExecuteCmd(new MergedSetCurveCommand(project, p, pitdAbbr,
                    pitd?.xs.ToArray() ?? Array.Empty<int>(), pitd?.ys.ToArray() ?? Array.Empty<int>(), input.xs.ToArray(), input.ys.ToArray()));
            }
        }

        /// <summary>Adds the kerosampler expressions to the project when missing, without their resampler flags
        /// (version 2.0 registered them without, plus an "apit" curve that is dropped here) or under their
        /// older "autotune ..." names, as one undoable command.</summary>
        public static void EnsureRegistered(UProject project, DocManager docManager) {
            bool stale = project.expressions.ContainsKey("apit")
                || Descriptors.Any(d => !project.expressions.TryGetValue(d.abbr, out var have) || have.flag != d.flag || have.name != d.name);
            if (!stale) return;
            var abbrs = Abbrs;
            docManager.ExecuteCmd(new ConfigureExpressionsCommand(project,
                project.expressions.Values.Where(d => !abbrs.Contains(d.abbr) && d.abbr != "apit").Concat(Descriptors.Select(d => d.Clone())).ToArray()));
        }
    }
}
