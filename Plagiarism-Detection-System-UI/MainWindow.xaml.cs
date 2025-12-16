using System;
using System.Runtime.InteropServices; // DLL Import ke liye zaroori
using System.Threading.Tasks;
using System.Windows;
using Microsoft.Win32; // File Dialog ke liye

namespace Plagiarism_Detection_System_UI
{
    public partial class MainWindow : Window
    {
        // =========================================================
        // 1. LINKING C++ DLL (main.dll)
        // =========================================================

        // C++ Function: double CalculateSimilarity(const char* path1, const char* path2, int mode)
        [DllImport("main.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern double CalculateSimilarity(string path1, string path2, int mode);

        // C++ Function: double CalculateAIScore(const char* filePath)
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
            // User ko TXT, PDF aur DOCX select karne do
            dlg.Filter = "Supported Files|*.txt;*.pdf;*.docx|All Files|*.*";
            if (dlg.ShowDialog() == true) return dlg.FileName;
            return "";
        }

        // =========================================================
        // 3. PLAGIARISM CHECK BUTTONS (Strict & Rephrase)
        // =========================================================
        private async void BtnCheckStrict_Click(object sender, RoutedEventArgs e)
        {
            await RunPlagiarismCheck(1, "Strict Match");
        }

        private async void BtnCheckRephrase_Click(object sender, RoutedEventArgs e)
        {
            await RunPlagiarismCheck(2, "Rephrasing Match");
        }

        private async Task RunPlagiarismCheck(int mode, string type)
        {
            if (string.IsNullOrEmpty(txtFile1.Text) || string.IsNullOrEmpty(txtFile2.Text))
            {
                MessageBox.Show("Please select both files first!");
                return;
            }

            // CRITICAL: UI Thread se values capture karo background thread pe jaane se pehle
            string path1 = txtFile1.Text;
            string path2 = txtFile2.Text;

            SetLoading(true);
            lblVerdict.Text = $"Analyzing ({type})...";
            lblScore.Foreground = System.Windows.Media.Brushes.Gray;

            // Background Thread par heavy C++ calculation run karo
            double score = await Task.Run(() => CalculateSimilarity(path1, path2, mode));

            SetLoading(false);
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
        }

        // =========================================================
        // 4. AI DETECTION BUTTON
        // =========================================================
        private async void BtnCheckAI_Click(object sender, RoutedEventArgs e)
        {
            if (string.IsNullOrEmpty(txtFile2.Text))
            {
                MessageBox.Show("Please select Document 2 for AI Check.");
                return;
            }

            // UI Thread se value capture
            string filePath = txtFile2.Text;

            SetLoading(true);
            lblVerdict.Text = "Running GPT-2 Analysis...";
            lblScore.Foreground = System.Windows.Media.Brushes.Gray;

            // Background Thread par AI Score calculate karo
            double perplexity = await Task.Run(() => CalculateAIScore(filePath));

            SetLoading(false);
            lblScore.Text = $"{perplexity:F2}";

            // Logic: Low Perplexity (< 40) usually means AI
            if (perplexity > 0 && perplexity < 40)
            {
                lblScore.Foreground = System.Windows.Media.Brushes.Red;
                lblVerdict.Text = "⚠️ LIKELY AI GENERATED";
            }
            else if (perplexity >= 40)
            {
                lblScore.Foreground = System.Windows.Media.Brushes.LightGreen;
                lblVerdict.Text = "✅ Likely Human Written";
            }
            else
            {
                lblScore.Text = "Err";
                lblVerdict.Text = "Failed (Check Python Files)";
            }
        }

        // UI Loading State Helper
        private void SetLoading(bool isLoading)
        {
            lblLoading.Visibility = isLoading ? Visibility.Visible : Visibility.Collapsed;
        }
    }
}