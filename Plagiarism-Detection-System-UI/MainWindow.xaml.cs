using System;
using System.Runtime.InteropServices;
using System.Threading.Tasks;
using System.Windows;
using Microsoft.Win32;

namespace Plagiarism_Detection_System_UI
{
    public partial class MainWindow : Window
    {
        // 1. LINKING C++ DLL
        [DllImport("PlagiarismLib.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern double CalculateSimilarity(string path1, string path2, int mode);

        [DllImport("PlagiarismLib.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern double CalculateAIScore(string path);

        public MainWindow()
        {
            InitializeComponent();
        }

        // 2. BROWSE BUTTONS
        private void BtnBrowse1_Click(object sender, RoutedEventArgs e) => txtFile1.Text = SelectFile();
        private void BtnBrowse2_Click(object sender, RoutedEventArgs e) => txtFile2.Text = SelectFile();

        private string SelectFile()
        {
            OpenFileDialog dlg = new OpenFileDialog();
            dlg.Filter = "All Files|*.txt;*.pdf;*.docx";
            if (dlg.ShowDialog() == true) return dlg.FileName;
            return "";
        }

        // 3. CHECK BUTTONS LOGIC
        private async void BtnCheckStrict_Click(object sender, RoutedEventArgs e)
        {
            await RunPlagiarismCheck(1, "Strict Match");
        }

        private async void BtnCheckRephrase_Click(object sender, RoutedEventArgs e)
        {
            await RunPlagiarismCheck(2, "Rephrasing Match");
        }

        private async void BtnCheckAI_Click(object sender, RoutedEventArgs e)
        {
            if (string.IsNullOrEmpty(txtFile2.Text))
            {
                MessageBox.Show("Please select Document 2 first."); return;
            }

            // --- FIX START: Pehle text ko variable mein save karo ---
            string filePath = txtFile2.Text;
            // --- FIX END ---

            SetLoading(true);
            lblVerdict.Text = "Running AI Analysis...";
            lblScore.Foreground = System.Windows.Media.Brushes.Gray;

            // Ab variable pass karo, UI element nahi
            double perplexity = await Task.Run(() => CalculateAIScore(filePath));

            SetLoading(false);
            lblScore.Text = $"{perplexity:F2}";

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

        private async Task RunPlagiarismCheck(int mode, string type)
        {
            if (string.IsNullOrEmpty(txtFile1.Text) || string.IsNullOrEmpty(txtFile2.Text))
            {
                MessageBox.Show("Select both files!"); return;
            }

            // --- FIX START: UI Values ko Main Thread par capture karo ---
            string path1 = txtFile1.Text;
            string path2 = txtFile2.Text;
            // --- FIX END ---

            SetLoading(true);
            lblVerdict.Text = $"Analyzing ({type})...";
            lblScore.Foreground = System.Windows.Media.Brushes.Gray;

            // Ab Strings pass karo, TextBoxes nahi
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

        private void SetLoading(bool isLoading)
        {
            lblLoading.Visibility = isLoading ? Visibility.Visible : Visibility.Collapsed;
        }
    }
}