// Older projects carry the expressions as v1 "autotune ..." names, or as v2 (no resampler flags,
// plus an "apit" curve holding the user's PITD). Applying settings must bring both to the current
// descriptors, restore PITD once, and stay undoable.
using System; using System.Linq; using System.Threading; using System.Reflection;
using OpenUtau.Core; using OpenUtau.Core.Ustx; using Kerosampler;

var dm = DocManager.Inst;
typeof(DocManager).GetField("mainThread", BindingFlags.NonPublic | BindingFlags.Instance).SetValue(dm, Thread.CurrentThread);
var project = new UProject(); OpenUtau.Core.Format.Ustx.AddDefaultExpressions(project);
project.tracks.Add(new UTrack(project) { TrackNo = 0 });
var part = new UVoicePart { trackNo = 0, position = 0, Duration = 1920 }; project.parts.Add(part);
dm.ExecuteCmd(new LoadProjectNotification(project));
void Cmd(Action a) { dm.StartUndoGroup(); a(); dm.EndUndoGroup(); }
void Apply() => Cmd(() => { KeroSettings.RestorePitd(project); KeroSettings.EnsureRegistered(project, dm); });
string Show() => $"pitd=[{string.Join(",", part.curves.FirstOrDefault(c => c.abbr == "pitd")?.ys ?? new())}] " +
    $"apit={project.expressions.ContainsKey("apit")} aamt='{project.expressions["aamt"].name}' flag='{project.expressions["aamt"].flag}'";
UExpressionDescriptor Old(UExpressionDescriptor d, bool flag) =>
    new(d.name.Replace("kero ", "autotune "), d.abbr, d.min, d.max, d.defaultValue, flag ? d.flag : null);

// v1: flags present, old names
Cmd(() => dm.ExecuteCmd(new ConfigureExpressionsCommand(project,
    project.expressions.Values.Concat(KeroSettings.Descriptors.Select(d => Old(d, true))).ToArray())));
Console.WriteLine("v1 state:     " + Show());
Apply(); Console.WriteLine("after Apply:  " + Show());
dm.Undo(); Console.WriteLine("undo:         " + Show());

// v2: no flags, apit curve
var apit = new UExpressionDescriptor("autotune input pitch (cents)", "apit", -1200, 1200, 0) { type = UExpressionType.Curve };
Cmd(() => dm.ExecuteCmd(new ConfigureExpressionsCommand(project,
    project.expressions.Values.Where(d => !KeroSettings.Abbrs.Contains(d.abbr))
        .Concat(KeroSettings.Descriptors.Select(d => Old(d, false))).Append(apit).ToArray())));
Cmd(() => { dm.ExecuteCmd(new MergedSetCurveCommand(project, part, "apit", new int[0], new int[0], new[] { 600, 700, 800 }, new[] { 0, 35, 0 }));
            dm.ExecuteCmd(new MergedSetCurveCommand(project, part, "pitd", new int[0], new int[0], new[] { 500, 505, 900 }, new[] { -40, 0, 0 })); });
Console.WriteLine("v2 state:     " + Show());
Apply(); Console.WriteLine("after Apply:  " + Show());
Apply(); Console.WriteLine("Apply again:  " + Show());
