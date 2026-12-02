using System;
using System.Collections.Generic;
using System.Linq;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Controls.ApplicationLifetimes;
using OpenUtau.Core;
using OpenUtau.Core.Editing;
using OpenUtau.Core.Ustx;
using Serilog;

namespace Kerosampler {
    /// <summary>
    /// Appears in the piano roll under Batch Edits → External. OpenUtau creates external batch
    /// edits when the piano roll is built, so the constructor also starts the part sync.
    /// </summary>
    public class KeroPlugin : BatchEdit {
        static bool initialized;
        static readonly PartSync sync = new();

        public string Name => "Kero settings...";

        public KeroPlugin() {
            if (initialized) return;
            initialized = true;
            try {
                Log.Information("kerosampler: plugin loaded");
                DocManager.Inst.AddSubscriber(sync);
            } catch (Exception e) {
                Log.Error(e, "kerosampler: plugin init failed");
            }
        }

        public void Run(UProject project, UVoicePart part, List<UNote> selectedNotes, DocManager docManager) {
            var owner = (Application.Current?.ApplicationLifetime as IClassicDesktopStyleApplicationLifetime)?
                .Windows.FirstOrDefault(w => w.IsActive);
            SettingsWindow.Open(part, owner);
        }
    }
}
