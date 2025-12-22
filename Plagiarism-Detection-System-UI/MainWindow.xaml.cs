using System;
using System.Runtime.InteropServices; // Marshal ke liye zaroori
using System.Threading.Tasks;
using System.Windows;
using Microsoft.Win32;

namespace Plagiarism_Detection_System_UI
{
    public partial class MainWindow : Window
    {
        // =========================================================
        // 1. LINKING C++ DLL (UPDATED)
        // =========================================================

        // Change 1: Function name is now 'GetAnalysisReport'
        // Change 2: Return type is 'IntPtr' (Pointer) to prevent crashes
        [DllImport("main.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr GetAnalysisReport(string path1, string path2, int mode);

        // This remains same (returns number)
        [DllImport("main.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern double CalculateAIScore(string path);

        public MainWindow()
        {
            InitializeComponent();
        }

        // =========================================================
        // 2. FILE BROWSING LOGIC
        // =========================================================
        private void BtnBrowse1_Click(object sender, RoutedEventArgs e) => txtFile1.Text = SelectFile();
        private void BtnBrowse2_Click(object sender, RoutedEventArgs e) => txtFile2.Text = SelectFile();

        private string SelectFile()
        {
            OpenFileDialog dlg = new OpenFileDialog();
            dlg.Filter = "Supported Files|*.txt;*.pdf;*.docx|All Files|*.*";
            if (dlg.ShowDialog() == true) return dlg.FileName;
            return "";
        }

        // =========================================================
        // 3. PLAGIARISM CHECK (UPDATED FOR DETAILS)
        // =========================================================
        private async void BtnCheckStrict_Click(object sender, RoutedEventArgs e) => await RunAnalysis(1, "Strict Match");
        private async void BtnCheckRephrase_Click(object sender, RoutedEventArgs e) => await RunAnalysis(2, "Rephrasing Match");

        private async Task RunAnalysis(int mode, string type)
        {
            if (string.IsNullOrEmpty(txtFile1.Text) || string.IsNullOrEmpty(txtFile2.Text))
            {
                MessageBox.Show("Please select both files first!");
                return;
            }

            string p1 = txtFile1.Text;
            string p2 = txtFile2.Text;

            SetLoading(true);
            lblVerdict.Text = $"Analyzing ({type})...";

            // Check if txtDetails exists (Agar aapne XAML mein add kiya hai)
            if (txtDetails != null) txtDetails.Text = "Processing... Please wait.";

            // --- CRITICAL CHANGE: Receive Pointer instead of String ---
            IntPtr ptr = await Task.Run(() => GetAnalysisReport(p1, p2, mode));

            SetLoading(false);

            // Convert Pointer to String safely
            string rawResult = Marshal.PtrToStringAnsi(ptr);

            if (string.IsNullOrEmpty(rawResult))
            {
                lblScore.Text = "Error";
                lblVerdict.Text = "DLL returned empty result.";
                return;
            }

            // --- PARSING LOGIC: "SCORE|DETAILS" ---
            try
            {
                string[] parts = rawResult.Split('|');
                double score = double.Parse(parts[0]);
                string details = parts.Length > 1 ? parts[1] : "No details available.";

                // 1. Update Score
                lblScore.Text = $"{score:F2}%";

                if (score > 25)
                {
                    lblScore.Foreground = System.Windows.Media.Brushes.Red;
                    lblVerdict.Text = $"⚠️ Plagiarism Detected";
                }
                else
                {
                    lblScore.Foreground = System.Windows.Media.Brushes.LightGreen;
                    lblVerdict.Text = "✅ Unique Content";
                }

                // 2. Update Details Box (Agar XAML mein hai)
                if (txtDetails != null) txtDetails.Text = details;
            }
            catch
            {
                lblScore.Text = "Err";
                lblVerdict.Text = "Data Parsing Failed.";
            }
        }

        // =========================================================
        // 4. AI DETECTION BUTTON
        // =========================================================
        private async void BtnCheckAI_Click(object sender, RoutedEventArgs e)
        {
            if (string.IsNullOrEmpty(txtFile2.Text))
            {
                MessageBox.Show("Select Doc 2."); return;
            }

            string filePath = txtFile2.Text;

            SetLoading(true);
            lblVerdict.Text = "Running AI Analysis...";
            if (txtDetails != null) txtDetails.Text = "Checking perplexity...";

            double perplexity = await Task.Run(() => CalculateAIScore(filePath));

            SetLoading(false);
            lblScore.Text = $"{perplexity:F2}";

            if (perplexity > 0 && perplexity < 40)
            {
                lblScore.Foreground = System.Windows.Media.Brushes.Red;
                lblVerdict.Text = "⚠️ LIKELY AI GENERATED";
                if (txtDetails != null) txtDetails.Text = "Low perplexity detected (<40). The text structure is very predictable, which is a strong indicator of AI generation.";
            }
            else if (perplexity >= 40)
            {
                lblScore.Foreground = System.Windows.Media.Brushes.LightGreen;
                lblVerdict.Text = "✅ Likely Human Written";
                if (txtDetails != null) txtDetails.Text = "High perplexity detected (>40). The text has variance and complexity typical of human writing.";
            }
            else
            {
                lblScore.Text = "Err";
                lblVerdict.Text = "Failed (Check Python)";
            }
        }

        private void SetLoading(bool isLoading)
        {
            lblLoading.Visibility = isLoading ? Visibility.Visible : Visibility.Collapsed;
        }
    }
}