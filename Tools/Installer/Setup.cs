using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Threading;
using System.Windows.Forms;

[assembly: AssemblyTitle("Shadyport")]
[assembly: AssemblyProduct("Shadyport")]
[assembly: AssemblyDescription("Shadyport installer and updater")]

namespace Shadyport
{
    class FlatButton : Button
    {
        public Color Face = Color.FromArgb(255, 193, 26), Ink = Color.FromArgb(12, 23, 38);
        bool hot;

        public FlatButton()
        {
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer, true);
            Cursor = Cursors.Hand;
        }
        protected override void OnMouseEnter(EventArgs e) { hot = true; Invalidate(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { hot = false; Invalidate(); base.OnMouseLeave(e); }
        protected override void OnPaint(PaintEventArgs e)
        {
            using (var brush = new SolidBrush(hot ? ControlPaint.Light(Face, .4f) : Face)) e.Graphics.FillRectangle(brush, ClientRectangle);
            if (Focused && ShowFocusCues) using (var pen = new Pen(Color.White, 2)) e.Graphics.DrawRectangle(pen, 2, 2, Width - 5, Height - 5);
            TextRenderer.DrawText(e.Graphics, Text, Font, ClientRectangle, Ink, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
        }
    }

    class Bar : Control
    {
        double level;

        public Bar()
        {
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer, true);
            TabStop = false;
        }
        public double Level { set { level = Math.Max(0, Math.Min(1, value)); Invalidate(); } }
        protected override void OnPaint(PaintEventArgs e)
        {
            e.Graphics.Clear(Color.FromArgb(33, 48, 68));
            using (var brush = new SolidBrush(Color.FromArgb(255, 193, 26))) e.Graphics.FillRectangle(brush, 0, 0, (int)(Width * level), Height);
        }
    }

    class SetupForm : Form
    {
        static readonly Color Night = Color.FromArgb(12, 23, 38), Deep = Color.FromArgb(33, 48, 68), Fog = Color.FromArgb(168, 189, 208);
        readonly Game game;
        readonly bool register;
        readonly Label status = new Label(), place = new Label();
        readonly Bar bar = new Bar();
        readonly FlatButton main = new FlatButton(), second = new FlatButton();
        Action onMain, onSecond;
        bool busy;

        public SetupForm(Game game, bool register, bool launcher)
        {
            this.game = game;
            this.register = register;
            AutoScaleDimensions = new SizeF(96, 96);
            AutoScaleMode = AutoScaleMode.Dpi;
            Text = "Shadyport";
            Icon = Icon.ExtractAssociatedIcon(Assembly.GetExecutingAssembly().Location);
            ClientSize = new Size(560, 300);
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;
            StartPosition = FormStartPosition.CenterScreen;
            BackColor = Night;
            ForeColor = Color.White;
            Font = new Font("Segoe UI", 10);
            var logo = new PictureBox
            {
                Image = Image.FromStream(Assembly.GetExecutingAssembly().GetManifestResourceStream("logo.png")),
                SizeMode = PictureBoxSizeMode.Zoom, Bounds = new Rectangle(40, 38, 480, 54)
            };
            status.SetBounds(40, 122, 480, 46);
            place.SetBounds(40, 170, 480, 22);
            place.ForeColor = Fog;
            place.AutoEllipsis = true;
            place.Text = game.Root;
            bar.SetBounds(40, 202, 480, 8);
            main.SetBounds(350, 236, 170, 40);
            second.SetBounds(200, 236, 140, 40);
            second.Face = Deep;
            second.Ink = Color.White;
            main.Font = second.Font = new Font("Segoe UI Semibold", 10.5f);
            main.Click += delegate { if (onMain != null) onMain(); };
            second.Click += delegate { if (onSecond != null) onSecond(); };
            Controls.AddRange(new Control[] { logo, status, place, bar, main, second });
            game.Report = (text, level) => Ui(delegate { status.Text = text; bar.Level = level; });
            if (launcher || game.Installed != null) Present(Lang.Of("Looking for a new version", "A procurar uma versão nova"));
            else Welcome();
        }

        protected override void OnShown(EventArgs e)
        {
            base.OnShown(e);
            if (onMain == null) Begin();
        }

        protected override void OnFormClosing(FormClosingEventArgs e)
        {
            // The worker stops at the next block. The download continues later from there.
            game.Cancelled = true;
            if (busy && e.CloseReason == CloseReason.UserClosing) { e.Cancel = true; Enabled = false; }
            base.OnFormClosing(e);
        }

        void Ui(Action action) { if (IsHandleCreated && !IsDisposed) BeginInvoke(action); }

        void Present(string text, string label = null, Action action = null, string other = null, Action otherAction = null)
        {
            status.Text = text;
            onMain = action;
            onSecond = otherAction;
            main.Text = label;
            second.Text = other;
            main.Visible = label != null;
            second.Visible = other != null;
            bar.Visible = label == null;
            if (label != null) ActiveControl = main;
        }

        void Welcome()
        {
            place.Text = game.Root;
            Present(Lang.Of("Installs the game in this folder. It then updates itself whenever you open it.",
                "Instala o jogo nesta pasta. Depois atualiza-se sozinho sempre que o abrires."),
                Lang.Of("Install", "Instalar"), Begin, Lang.Of("Change folder", "Mudar pasta"), Choose);
        }

        void Choose()
        {
            using (var dialog = new FolderBrowserDialog())
            {
                dialog.Description = Lang.Of("Where do you want to install Shadyport?", "Onde queres instalar o Shadyport?");
                var start = game.Root;
                while (start != null && !Directory.Exists(start)) start = Path.GetDirectoryName(start);
                dialog.SelectedPath = start;
                if (dialog.ShowDialog(this) != DialogResult.OK || dialog.SelectedPath.Length == 0) return;
                try { game.MoveTo(Game.Inside(dialog.SelectedPath)); }
                catch (Exception error)
                {
                    if (!(error is UnauthorizedAccessException || error is IOException || error is ArgumentException)) throw;
                    status.Text = Lang.Of("That folder cannot be opened. Choose another one.", "Não é possível abrir essa pasta. Escolhe outra.");
                    return;
                }
                Welcome();
            }
        }

        void Begin()
        {
            bar.Level = 0;
            Present(Lang.Of("Looking for a new version", "A procurar uma versão nova"));
            busy = true;
            new Thread(delegate()
            {
                Exception failure = null;
                try { Program.Update(game, register); }
                catch (Exception error) { failure = error; }
                Ui(delegate { busy = false; Done(failure); });
            }) { IsBackground = true }.Start();
        }

        void Done(Exception failure)
        {
            if (game.Cancelled || failure is OperationCanceledException) { Close(); return; }
            if (failure == null) { Play(); return; }
            if (!(failure is SetupError)) game.Log(failure.ToString());
            var text = failure is SetupError ? failure.Message :
                Lang.Of("Something went wrong. Details are in ", "Algo correu mal. Os detalhes estão em ") + Path.Combine(game.Root, "setup.log");
            // Without a connection the installed version still opens.
            if (game.Installed != null)
                Present(text, Lang.Of("Try again", "Tentar de novo"), Begin, Lang.Of("Play anyway", "Jogar assim"), Play);
            else Present(text, Lang.Of("Try again", "Tentar de novo"), Begin, Lang.Of("Change folder", "Mudar pasta"), Choose);
        }

        void Play()
        {
            try { game.Play(); Close(); }
            catch (Exception error)
            {
                game.Log("play " + error.Message);
                Present(Lang.Of("Windows did not open the game.", "O Windows não abriu o jogo."), Lang.Of("Try again", "Tentar de novo"), Play);
            }
        }
    }

    static class Program
    {
        public static void Update(Game game, bool register)
        {
            game.Claim();
            game.Recover();
            var first = game.Installed == null;
            var release = game.Latest();
            if (release.Version == game.Installed) return;
            game.Install(release);
            if (register) Desktop.Register(game, first);
        }

        static string Value(List<string> args, string name, string fallback)
        {
            var at = args.IndexOf(name);
            return at >= 0 && at + 1 < args.Count ? args[at + 1] : fallback;
        }

        static int Uninstall(Game game, bool silent, bool register)
        {
            if (!silent && MessageBox.Show(Lang.Of("Remove Shadyport, its settings and its saved progress from this computer?",
                "Remover o Shadyport, as definições e o progresso guardado deste computador?"), "Shadyport",
                MessageBoxButtons.YesNo, MessageBoxIcon.Warning, MessageBoxDefaultButton.Button2) != DialogResult.Yes) return 1;
            try
            {
                game.Remove();
                if (register) Desktop.Unregister();
            }
            catch (Exception error)
            {
                if (!silent) MessageBox.Show(error.Message, "Shadyport", MessageBoxButtons.OK, MessageBoxIcon.Error);
                return 2;
            }
            Desktop.DeleteLauncher(game);
            return 0;
        }

        // --silent: no window, the result is the exit code. --no-register: no shortcuts or registry.
        // --dir and --source replace the folder and the feed. Tests/Installer.ps1 uses all of them.
        [STAThread]
        static int Main(string[] line)
        {
            var args = new List<string>(line);
            var self = Assembly.GetExecutingAssembly().Location;
            var launcher = Path.GetFileName(self) == "Shadyport Launcher.exe";
            var root = Value(args, "--dir", launcher ? Path.GetDirectoryName(self) : Desktop.Current() ??
                Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), @"Programs\Shadyport"));
            bool silent = args.Contains("--silent"), register = !args.Contains("--no-register"), only;
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            var game = new Game(root, Value(args, "--source", Feed.Url));
            using (new Mutex(true, @"Local\Shadyport-Setup", out only))
            {
                if (!only) return 3;
                if (args.Contains("--uninstall")) return Uninstall(game, silent, register);
                if (silent)
                {
                    try { Update(game, register); return 0; }
                    catch (Exception error) { game.Log("silent " + error.Message); return 2; }
                }
                Application.Run(new SetupForm(game, register, launcher));
                return 0;
            }
        }
    }
}
