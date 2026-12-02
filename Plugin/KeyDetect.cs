using System;
using System.Linq;
using OpenUtau.Core.Ustx;

namespace Kerosampler {
    /// <summary>Guesses a part's key from its notes (Krumhansl-Kessler key profiles).</summary>
    static class KeyDetect {
        static readonly double[] Major = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
        static readonly double[] Minor = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
        static readonly int[][] ScaleSteps = { new[] { 0, 2, 4, 5, 7, 9, 11 }, new[] { 0, 2, 3, 5, 7, 8, 10 } };

        /// <summary>Key (0 = C) and scale (0 major, 1 minor), plus the share of note time inside
        /// that scale. Null when the part has no notes.</summary>
        public static (int Key, int Scale, double InScale)? Detect(UVoicePart part) {
            var hist = new double[12];
            foreach (var note in part.notes) hist[((note.tone % 12) + 12) % 12] += note.duration;
            double total = hist.Sum();
            if (total <= 0) return null;

            (int key, int scale, double r) best = (0, 0, double.MinValue);
            for (int scale = 0; scale < 2; scale++) {
                var profile = scale == 0 ? Major : Minor;
                for (int key = 0; key < 12; key++) {
                    double r = Correlation(hist, i => profile[((i - key) % 12 + 12) % 12]);
                    if (r > best.r) best = (key, scale, r);
                }
            }
            double inside = ScaleSteps[best.scale].Sum(step => hist[(best.key + step) % 12]) / total;
            return (best.key, best.scale, inside);
        }

        static double Correlation(double[] x, Func<int, double> y) {
            double mx = x.Average(), my = Enumerable.Range(0, 12).Average(y);
            double sxy = 0, sxx = 0, syy = 0;
            for (int i = 0; i < 12; i++) {
                double dx = x[i] - mx, dy = y(i) - my;
                sxy += dx * dy; sxx += dx * dx; syy += dy * dy;
            }
            return sxx > 0 && syy > 0 ? sxy / Math.Sqrt(sxx * syy) : 0;
        }
    }
}
