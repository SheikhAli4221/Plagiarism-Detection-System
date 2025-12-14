#include <iostream>
#include <windows.h>
#include <commdlg.h>
#include <string>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <regex>
#include <set>
#include <sstream>
#include <iomanip>
#include <vector>

using namespace std;

// =========================================================
// 1. FILE SELECTOR
// =========================================================
class FileSelector {
public:
    string selectFile() {
        char filename[MAX_PATH];
        OPENFILENAMEA ofn;
        ZeroMemory(&ofn, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = NULL;
        ofn.lpstrFile = filename;
        ofn.lpstrFile[0] = '\0';
        ofn.nMaxFile = sizeof(filename);
        ofn.lpstrFilter = "Document Files (*.txt;*.pdf;*.docx)\0*.txt;*.pdf;*.docx\0All Files (*.*)\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

        cout << "Opening File Explorer..." << endl;
        if (GetOpenFileNameA(&ofn)) return string(ofn.lpstrFile);
        return "";
    }
};

// =========================================================
// 2. LINKED LIST STRUCTURES
// =========================================================
struct Node {
    string sentence;
    Node* next;
    Node(string val) : sentence(val), next(nullptr) {}
};

class LinkedList {
public:
    Node* head;
    LinkedList() : head(nullptr) {}

    ~LinkedList() { clear(); }

    void clear() {
        Node* current = head;
        while (current) {
            Node* nxt = current->next;
            delete current;
            current = nxt;
        }
        head = nullptr;
    }

    void addSentence(const string& text) {
        if (text.length() < 3) return;
        Node* newNode = new Node(text);
        if (!head) head = newNode;
        else {
            Node* temp = head;
            while (temp->next) temp = temp->next;
            temp->next = newNode;
        }
    }

    int size() const {
        int count = 0;
        Node* temp = head;
        while (temp) { count++; temp = temp->next; }
        return count;
    }
};

// =========================================================
// 3. TEXT UTILITIES
// =========================================================
class TextUtils {
    set<string> stopWords = {"the", "is", "at", "which", "on", "in", "a", "an", "and", "or", "to", "of", "for", "with", "as", "by", "that", "this", "it", "be", "are", "was", "from"};

public:
    string readFile(const string& path) {
        string extension = "";
        size_t dotPos = path.find_last_of(".");
        if (dotPos != string::npos) {
            extension = path.substr(dotPos);
            // Convert to lowercase manually for comparison
            for (auto & c: extension) c = tolower(c);
        }

        // Agar Text file hai, toh direct padh lo (Fast)
        if (extension == ".txt") {
            ifstream file(path);
            string content = "", line;
            if (!file.is_open()) return "";
            while (getline(file, line)) content += line + " ";
            file.close();
            return content;
        }
        
        // Agar PDF ya DOCX hai, toh Python Converter use karo
        else if (extension == ".pdf" || extension == ".docx") {
            cout << "[Converting " << extension << " to Text...] ";
            
            // Command: python file_converter.py "file.pdf"
            string command = "python file_converter.py \"" + path + "\"";
            system(command.c_str());

            // Ab 'temp_read.txt' padho jo Python ne banayi hai
            ifstream tempFile("temp_read.txt");
            string content = "", line;
            if (tempFile.is_open()) {
                while (getline(tempFile, line)) content += line + " ";
                tempFile.close();
                // Optional: Delete temp file after reading
                remove("temp_read.txt"); 
                cout << "Done.\n";
                return content;
            } else {
                cout << "Failed.\n";
                return "";
            }
        }
        return "";
    }

    string cleanText(const string& raw) {
        string temp = "";
        for (char c : raw) {
            if (isalnum(c) || c == ' ') temp += tolower(c);
            else temp += ' ';
        }
        stringstream ss(temp), out;
        string word;
        while (ss >> word) {
            if (!out.str().empty()) out << " ";
            out << word;
        }
        return out.str();
    }

    void tokenizeAndStore(const string& content, LinkedList& list) {
        regex re("[.!?]+");
        sregex_token_iterator it(content.begin(), content.end(), re, -1);
        sregex_token_iterator end;
        for (; it != end; ++it) {
            string token = cleanText(it->str());
            if (token.length() > 3) list.addSentence(token);
        }
    }

    set<string> getKeywords(const string& sentence) {
        set<string> keywords;
        stringstream ss(sentence);
        string word;
        while(ss >> word) {
            if (stopWords.find(word) == stopWords.end() && word.length() > 2) {
                keywords.insert(word);
            }
        }
        return keywords;
    }

    set<string> generateNGrams(const string& sentence, int n) {
        set<string> grams;
        vector<string> words;
        stringstream ss(sentence);
        string w;
        while (ss >> w) words.push_back(w);
        if (words.size() < n) return grams;

        for (size_t i = 0; i <= words.size() - n; i++) {
            string gram = "";
            for (int j = 0; j < n; j++) {
                if (j > 0) gram += " ";
                gram += words[i + j];
            }
            grams.insert(gram);
        }
        return grams;
    }
};

// =========================================================
// 4. DETECTION LOGIC (UPDATED FOR STRUCTURED OUTPUT)
// =========================================================

// --- NEW STRUCT FOR FRONTEND-FRIENDLY OUTPUT ---
struct MatchPair {
    string sourceSentence;  // From Doc 1
    string matchedSentence; // From Doc 2
    string matchType;       // "Exact", "Partial", "Rephrased"
    double score;
};

struct Report {
    double similarityScore;
    vector<MatchPair> details; // Stores the pairs instead of a single string
    int modeUsed;
};

class PlagiarismDetector {
    TextUtils utils;

public:
    Report analyze(LinkedList& doc1, LinkedList& doc2, int mode) {
        Report report;
        report.modeUsed = mode;
        report.similarityScore = 0.0; // Initialize to 0

        // --- MODE 1: STRICT (3-Grams) - FINAL POLISH ---
        if (mode == 1) {
            // 1. Build Doc 2 Lookup Set
            set<string> doc2NGrams;
            Node* curr = doc2.head;
            while (curr) {
                set<string> g = utils.generateNGrams(curr->sentence, 3);
                doc2NGrams.insert(g.begin(), g.end());
                curr = curr->next;
            }

            // 2. Compare Doc 1 against Doc 2
            curr = doc1.head;
            int sentencesWithOverlap = 0; 

            while (curr) {
                set<string> sGrams = utils.generateNGrams(curr->sentence, 3);
                bool flagged = false;
                
                // Fast Check: Does this sentence have ANY shared 3-gram?
                for(const string& g : sGrams) {
                    if(doc2NGrams.count(g)) { flagged = true; break; }
                }

                if (flagged) {
                    sentencesWithOverlap++; 

                    // HUNT for the specific sentence in Doc 2 that matches best
                    Node* bestMatchNode = nullptr;
                    int maxOverlapCount = 0;
                    
                    Node* inner = doc2.head;
                    while(inner) {
                        // Check Exact Match First (Fastest)
                        if (inner->sentence == curr->sentence) {
                             bestMatchNode = inner; 
                             maxOverlapCount = 999; // Force pick
                             break; 
                        }
                        
                        // If not exact, count how many 3-grams they share
                        set<string> iGrams = utils.generateNGrams(inner->sentence, 3);
                        int overlap = 0;
                        for(const string& g : sGrams) {
                            if(iGrams.count(g)) overlap++;
                        }
                        
                        // Keep track of the best candidate
                        if (overlap > maxOverlapCount) {
                            maxOverlapCount = overlap;
                            bestMatchNode = inner;
                        }
                        inner = inner->next;
                    }

                    // Calculate a rough similarity score based on overlap
                    double score = 0.0;
                    if (maxOverlapCount == 999) score = 100.0;
                    else if (sGrams.size() > 0) score = ((double)maxOverlapCount / sGrams.size()) * 100.0;

                    // Add to detailed report
                    MatchPair pair;
                    pair.sourceSentence = curr->sentence;
                    pair.matchedSentence = (bestMatchNode) ? bestMatchNode->sentence : "[Hidden Match]";
                    pair.matchType = (score == 100.0) ? "[EXACT COPY]" : "[PARTIAL MATCH]";
                    pair.score = score; 
                    report.details.push_back(pair);
                }
                curr = curr->next;
            }

            int totalSentences = doc1.size();
            report.similarityScore = (totalSentences > 0) 
                ? ((double)sentencesWithOverlap / totalSentences) * 100.0 
                : 0.0;
        }
        
        // --- MODE 2: REPHRASING (Keyword Jaccard) ---
        else {
            int flaggedSentences = 0;
            int totalSentences = doc1.size();

            // 1. Pre-calculate Doc 2 Keywords (Cache)
            vector<pair<string, set<string>>> doc2Cache; 
            Node* curr2 = doc2.head;
            while(curr2) {
                doc2Cache.push_back({curr2->sentence, utils.getKeywords(curr2->sentence)});
                curr2 = curr2->next;
            }

            // 2. Run Comparison
            Node* outer = doc1.head;
            while(outer) {
                set<string> s1 = utils.getKeywords(outer->sentence);
                
                double bestSim = 0.0;
                string bestMatchStr = "";

                // Iterate through the CACHE
                for(const auto& entry : doc2Cache) {
                    const string& doc2Sentence = entry.first;
                    const set<string>& s2 = entry.second;

                    vector<string> inter;
                    set_intersection(s1.begin(), s1.end(), s2.begin(), s2.end(), back_inserter(inter));
                    
                    double u = s1.size() + s2.size() - inter.size();
                    double sim = (u > 0) ? (inter.size() / u) * 100.0 : 0.0;
                    
                    if (sim > bestSim) {
                        bestSim = sim;
                        bestMatchStr = doc2Sentence;
                    }
                }
                
                if (bestSim > 30.0) {
                    flaggedSentences++;
                    MatchPair pair;
                    pair.sourceSentence = outer->sentence;
                    pair.matchedSentence = bestMatchStr;
                    pair.matchType = "[REPHRASED]";
                    pair.score = bestSim;
                    report.details.push_back(pair);
                }
                outer = outer->next;
            }
            report.similarityScore = (totalSentences > 0) ? ((double)flaggedSentences / totalSentences) * 100.0 : 0.0;
        }

        return report;
    }

    //Mode 3 AI detection (Perplexity based)
    void checkAIAuthorship(string path) {
        cout << "\n[AI DETECTOR] Analyzing writing style & perplexity..." << endl;
        cout << "Loading GPT-2 Model (Python Bridge)... This may take a few seconds.\n";

        string command = "python ai_detector.py \"" + path + "\" > ai_score.txt";
        system(command.c_str());

        ifstream resultFile("ai_score.txt");
        double perplexity = 0.0;
        
        if (resultFile.is_open()) {
            resultFile >> perplexity;
            resultFile.close();
        }

        cout << "\n--------------------------------------------\n";
        cout << "          AI AUTHORSHIP REPORT              \n";
        cout << "--------------------------------------------\n";
        cout << "Perplexity Score: " << perplexity << endl;

        if (perplexity == 0.0) {
            cout << "Error: Could not analyze (Text too short or Python error).\n";
        }
        else if (perplexity < 40.0) {
            cout << "VERDICT: [LIKELY AI GENERATED]" << endl;
            cout << "Reason: Text is very smooth and predictable (Low perplexity).\n";
        }
        else if (perplexity < 80.0) {
            cout << "VERDICT: [MIXED / HYBRID]" << endl;
            cout << "Reason: Contains mix of common phrases and human edits.\n";
        }
        else {
            cout << "VERDICT: [LIKELY HUMAN WRITTEN]" << endl;
            cout << "Reason: High variance and creativity detected.\n";
        }
        cout << "--------------------------------------------\n";
        cout << "Press Enter to return..."; 
        cin.ignore(); 
        cin.get();
    }


};

// =========================================================
// 5. MAIN EXECUTION (CLEAN OUTPUT)
// =========================================================
int main() {
    FileSelector selector;
    TextUtils utils;
    PlagiarismDetector detector;
    LinkedList doc1, doc2;
    string path1, path2;
    bool filesLoaded = false;

    while (true) {
        system("cls");
        cout << "============================================\n";
        cout << "      SMART PLAGIARISM DETECTOR (FINAL)     \n";
        cout << "============================================\n";

        if (!filesLoaded) {
            cout << "1. Load Files\n2. Exit\nChoice: ";
        } else {
            cout << "1. Load NEW Files\n";
            cout << "2. Run Mode 1: STRICT (Lazy Copies)\n";
            cout << "3. Run Mode 2: REPHRASING (Scrambled Words)\n";
            cout << "4. Check if a Document is AI Written (AI Detection)\n";
            cout << "5. Exit\nChoice: ";
        }

        int choice;
        cin >> choice;

        if (choice == 1) {
            cout << "\n[Select Document 1]..." << endl;
            path1 = selector.selectFile();
            if (path1.empty()) continue;

            cout << "[Select Document 2]..." << endl;
            path2 = selector.selectFile();
            if (path2.empty()) continue;

            doc1.clear(); doc2.clear();
            string text1 = utils.readFile(path1);
            string text2 = utils.readFile(path2);
            utils.tokenizeAndStore(text1, doc1);
            utils.tokenizeAndStore(text2, doc2);

            filesLoaded = true;
            cout << "\nFiles Loaded!\nDoc1 Sentences: " << doc1.size() << " | Doc2 Sentences: " << doc2.size() << endl;
            cout << "Press Enter to continue..."; cin.ignore(); cin.get();
        }
        else if ((choice == 2 || choice == 3) && filesLoaded) {
            int mode = (choice == 2) ? 1 : 2; 

            cout << "\nAnalyzing... \n";
            Report result = detector.analyze(doc1, doc2, mode);

            cout << "\n--------------------------------------------\n";
            cout << "              FINAL REPORT                  \n";
            cout << "--------------------------------------------\n";
            cout << "Mode: " << ((mode == 1) ? "STRICT (3-Gram)" : "REPHRASING (Keyword)") << endl;
            cout << "Similarity Score: " << fixed << setprecision(2) << result.similarityScore << "%\n";

            // Interpretation
            if (mode == 1) {
                 if (result.similarityScore > 15.0) cout << "VERDICT: [PLAGIARISM DETECTED] (Lazy Copying)\n";
                 else cout << "VERDICT: [SAFE] (Content seems unique)\n";
            } else {
                 if (result.similarityScore > 40.0) cout << "VERDICT: [PLAGIARISM DETECTED] (Heavy Rephrasing)\n";
                 else cout << "VERDICT: [SAFE] (Topics differ)\n";
            }

            cout << "\n--- DETAILED EVIDENCE ---\n";
            if (!result.details.empty()) {
                int count = 1;
                // Loop through our "Frontend Ready" structured data
                for(const auto& item : result.details) {
                    if (count > 20) { cout << "... (More matches hidden) ...\n"; break; }
                    
                    cout << count++ << ". " << item.matchType << " (Sim: " << (int)item.score << "%)\n";
                    cout << "   Doc 1: \"" << item.sourceSentence << "\"\n";
                    cout << "   Doc 2: \"" << item.matchedSentence << "\"\n";
                    cout << "------------------------------------------------\n";
                }
            } else {
                cout << "(No suspicious sentences found)\n";
            }
            cout << "\nPress Enter to return to menu..."; cin.ignore(); cin.get();
        }
        else if (choice == 4 && filesLoaded) {
            cout<<"On which document you want to perform AI Check?"<<endl;
            cout<<"1. Document 1"<<endl;
            cout<<"2. Document 2"<<endl;
            cout<<"Choice: ";
            int docChoice; 
            cin>>docChoice;
            string path = (docChoice == 1) ? path1 : path2;
            detector.checkAIAuthorship(path);
        }
        else if (choice == 5 || (!filesLoaded && choice == 2)) {
            cout << "Exiting...\n"; break;
        }
    }
    return 0;
}