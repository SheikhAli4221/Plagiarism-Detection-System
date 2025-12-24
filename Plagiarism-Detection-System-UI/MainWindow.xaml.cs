using System;
using System.Runtime.InteropServices;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Animation; // For Animations
using System.Windows.Shapes;
using Microsoft.Win32;

namespace Plagiarism_Detection_System_UI
{
    public partial class MainWindow : Window
    {
        [DllImport("main.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr GetAnalysisReport(string path1, string path2, int mode);

        [DllImport("main.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern double CalculateAIScore(string path);

        public MainWindow()
        {
            InitializeComponent();
            UpdateRing(ringPlag, lblPlagScore, 0);
            UpdateRing(ringAI, lblAIScore, 0);
        }

        // ============================================
        // 1. STARTUP ANIMATION
        // ============================================
        private async void Window_Loaded(object sender, RoutedEventArgs e)
        {
            // Wait 2.5 seconds like a splash screen
            await Task.Delay(2500);

            // Fade out the overlay
            DoubleAnimation fadeOut = new DoubleAnimation(1, 0, TimeSpan.FromSeconds(0.5));
            fadeOut.Completed += (s, _) => StartupOverlay.Visibility = Visibility.Collapsed;
            StartupOverlay.BeginAnimation(Grid.OpacityProperty, fadeOut);
        }

        // ============================================
        // 2. LOADING SPINNER ANIMATION
        // ============================================
        private void ToggleRingLoading(bool isLoading, Ellipse ring, RotateTransform rotateTransform, TextBlock label)
        {
            if (isLoading)
            {
                // CHANGE COLOR TO GOLD FOR LOADING
                ring.Stroke = (Brush)FindResource("GradientGold"); // Or just Brushes.Gold
                ring.Stroke = new SolidColorBrush(Color.FromRgb(255, 215, 0)); // Gold

                // Set a small dash to make rotation visible
                ring.StrokeDashArray = new DoubleCollection { 20, 100 };
                label.Text = "...";

                // Start Infinite Rotation
                DoubleAnimation rotateAnim = new DoubleAnimation(0, 360, TimeSpan.FromSeconds(1));
                rotateAnim.RepeatBehavior = RepeatBehavior.Forever;
                rotateTransform.BeginAnimation(RotateTransform.AngleProperty, rotateAnim);
            }
            else
            {
                // Stop Rotation
                rotateTransform.BeginAnimation(RotateTransform.AngleProperty, null);
                rotateTransform.Angle = -90; // Reset to top
            }
        }

        // ============================================
        // NAVIGATION & FILE BROWSING
        // ============================================
        private void NavPlagiarism_Click(object sender, RoutedEventArgs e) { ViewPlagiarism.Visibility = Visibility.Visible; ViewAI.Visibility = Visibility.Collapsed; }
        private void NavAI_Click(object sender, RoutedEventArgs e) { ViewPlagiarism.Visibility = Visibility.Collapsed; ViewAI.Visibility = Visibility.Visible; }

        private void BtnBrowsePlag1_Click(object sender, RoutedEventArgs e) =>
            txtPlagFile1.Text = SelectFile();
        private void BtnBrowsePlag2_Click(object sender, RoutedEventArgs e) => 
            txtPlagFile2.Text = SelectFile();
        private void BtnBrowseAI_Click(object sender, RoutedEventArgs e) => 
            txtAIFile.Text = SelectFile();

        private string SelectFile()
        {
            OpenFileDialog dlg = new OpenFileDialog();
            dlg.Filter = "Documents|*.txt;*.pdf;*.docx|All Files|*.*";
            if (dlg.ShowDialog() == true) return dlg.FileName;
            return "";
        }

        // ============================================
        // PLAGIARISM CHECK
        // ============================================
        private async void BtnStrict_Click(object sender, RoutedEventArgs e) => 
            await RunPlagiarismCheck(1);
        private async void BtnRephrase_Click(object sender, RoutedEventArgs e) => await 
            RunPlagiarismCheck(2);

        private async Task RunPlagiarismCheck(int mode)
        {
            if (string.IsNullOrEmpty(txtPlagFile1.Text) || string.IsNullOrEmpty(txtPlagFile2.Text))
            { MessageBox.Show("Select both documents."); return; }

            string p1 = txtPlagFile1.Text;
            string p2 = txtPlagFile2.Text;

            txtPlagDetails.Text = "Processing linguistic patterns...";

            // START ANIMATION
            ToggleRingLoading(true, ringPlag, transPlag, lblPlagScore);

            IntPtr ptr = await Task.Run(() => GetAnalysisReport(p1, p2, mode));

            // STOP ANIMATION
            ToggleRingLoading(false, ringPlag, transPlag, lblPlagScore);

            string result = Marshal.PtrToStringAnsi(ptr);
            if (string.IsNullOrEmpty(result)) return;

            try
            {
                string[] parts = result.Split('|');
                double score = double.Parse(parts[0]);
                string details = parts.Length > 1 ? parts[1] : "No details.";
                UpdateRing(ringPlag, lblPlagScore, score);
                txtPlagDetails.Text = details;
            }
            catch { txtPlagDetails.Text = "Error parsing."; }
        }

        // ============================================
        // AI DETECTION
        // ============================================
        private async void BtnRunAI_Click(object sender, RoutedEventArgs e)
        {
            if (string.IsNullOrEmpty(txtAIFile.Text)) { MessageBox.Show("Select file."); return; }

            string path = txtAIFile.Text;
            txtAIDetails.Text = "Calculating Perplexity & Burstiness...";

            // START ANIMATION
            ToggleRingLoading(true, ringAI, transAI, lblAIScore);

            double perplexity = await Task.Run(() => CalculateAIScore(path));

            // STOP ANIMATION
            ToggleRingLoading(false, ringAI, transAI, lblAIScore);

            double aiProbability = 0;
            if (perplexity > 0 && perplexity < 60)
            {
                aiProbability = 100 - perplexity;
                txtAIDetails.Text = $"⚠️ LIKELY AI GENERATED.\nPerplexity: {perplexity:F2}\nText is very predictable.";
            }
            else if (perplexity >= 60)
            {
                aiProbability = 10;
                txtAIDetails.Text = $"✅ LIKELY HUMAN.\nPerplexity: {perplexity:F2}\nText varies naturally.";
            }
            else
            {
                txtAIDetails.Text = "Analysis Failed.";
            }
            UpdateRing(ringAI, lblAIScore, aiProbability);
        }

        // ============================================
        // RING FILL LOGIC
        // ============================================
        private void UpdateRing(Ellipse ring, TextBlock label, double percentage)
        {
            if (ring == null) return;
            if (percentage < 0) percentage = 0;
            if (percentage > 100) percentage = 100;

            double thickness = ring.StrokeThickness;
            double diameter = ring.Width - thickness;
            if (double.IsNaN(diameter) || diameter <= 0) diameter = 140;

            double circumference = diameter * Math.PI;
            double fillPixels = (percentage / 100.0) * circumference;
            double gapPixels = circumference - fillPixels;

            double fillUnit = fillPixels / thickness;
            double gapUnit = gapPixels / thickness;

            Dispatcher.Invoke(() =>
            {
                if (percentage <= 0)
                {
                    ring.StrokeDashArray = new DoubleCollection { 0, 100 };
                    ring.Opacity = 0.3;
                    label.Text = "0%";
                }
                else
                {
                    ring.Opacity = 1.0;
                    ring.StrokeDashArray = new DoubleCollection { fillUnit, gapUnit };
                    label.Text = $"{Math.Round(percentage)}%";
                }

                if (percentage > 50)
                    ring.Stroke = new SolidColorBrush(Color.FromRgb(255, 69, 58)); // Red
                else if (percentage > 25)
                    ring.Stroke = new SolidColorBrush(Color.FromRgb(255, 165, 0)); // Orange
                else
                    ring.Stroke = label == lblAIScore
                        ? new SolidColorBrush(Color.FromRgb(142, 45, 226)) // Purple
                        : new SolidColorBrush(Color.FromRgb(0, 198, 255)); // Blue
            });
        }
    }
}