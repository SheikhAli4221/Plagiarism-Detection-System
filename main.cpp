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

// ==========================================
// 5. EXPORTED FUNCTIONS (DLL INTERFACE)
// ==========================================

// Helper to run python command hiddenly
string runPythonCommand(string script, string arg)
{
    // Command: cmd /c python script.py "arg"
    string cmd = "cmd.exe /C python " + script + " \"" + arg + "\" > temp_output.txt 2> nul";

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;

    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE; // Hide Process

    ZeroMemory(&pi, sizeof(pi));

    // Mutable buffer required for CreateProcess
    vector<char> cmdBuffer(cmd.begin(), cmd.end());
    cmdBuffer.push_back(0);

    // --- MAGIC HAPPENS HERE: CREATE_NO_WINDOW ---
    BOOL success = CreateProcessA(
        NULL,                   // App Name
        cmdBuffer.data(),       // Command Line
        NULL, NULL,             // Security Attributes
        TRUE,                   // Inherit Handles
        CREATE_NO_WINDOW,       // <--- YE FLAG WINDOW KO BLOCK KARTA HAI
        NULL, NULL,             // Env & Dir
        &si,                    // Startup Info
        &pi                     // Process Info
    );

    if (success)
    {
        // Wait for python to finish
        WaitForSingleObject(pi.hProcess, INFINITE);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }

    // Read Output
    ifstream file("temp_output.txt");
    string content = "", line;
    if (file.is_open())
    {
        while (getline(file, line))
            content += line;
        file.close();
    }
    
    // Cleanup
    remove("temp_output.txt");

    return content;
}

// =========================================================
// 1. FILE SELECTOR (No Changes)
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
        ofn.lpstrFilter = "Files (*.txt;*.pdf;*.docx)\0*.txt;*.pdf;*.docx\0All Files (*.*)\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
        if (GetOpenFileNameA(&ofn)) return string(ofn.lpstrFile);
        return "";
    }
};

// =========================================================
// 2. LINKED LIST STRUCTURES (No Changes)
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
// 3. TEXT UTILITIES (SIRF YAHAN CHANGE KIYA HAI PDF KE LIYE)
// =========================================================
class TextUtils {
    set<string> stopWords = {"the", "is", "at", "which", "on", "in", "a", "an", "and", "or", "to", "of", "for", "with", "as", "by", "that", "this", "it", "be", "are", "was", "from"};

public:
    // --- UPDATED READ FILE FUNCTION ---
    string readFile(const string& path) {
        string extension = "";
        size_t dotPos = path.find_last_of(".");
        if (dotPos != string::npos) {
            extension = path.substr(dotPos);
            for (auto & c: extension) c = tolower(c);
        }

        // 1. Agar TXT file hai -> Direct Read
        if (extension == ".txt") {
            ifstream file(path);
            string content = "", line;
            if (!file.is_open()) return "";
            while (getline(file, line)) content += line + " ";
            file.close();
            return content;
        }
        
        // 2. Agar PDF/DOCX hai -> Use Python Converter (Fixes Garbage Text)
        else if (extension == ".pdf" || extension == ".docx") {
            runPythonCommand("file_converter.py", path);
            // Temp file se clean text padhein
            ifstream tempFile("temp_read.txt");
            string content = "", line;
            if (tempFile.is_open()) {
                while (getline(tempFile, line)) content += line + " ";
                tempFile.close();
                remove("temp_read.txt"); // Safayi
                return content;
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

        // --- MODE 1: STRICT (Lazy Copying / 3-Grams) ---
        if (mode == 1) {
            // Build Doc 2 lookup set for scoring
            set<string> doc2NGrams;
            Node* curr = doc2.head;
            while (curr) {
                set<string> g = utils.generateNGrams(curr->sentence, 3);
                doc2NGrams.insert(g.begin(), g.end());
                curr = curr->next;
            }

            curr = doc1.head;
            while (curr) {
                set<string> sGrams = utils.generateNGrams(curr->sentence, 3);
                bool flagged = false;
                
                // Check if this sentence has ANY overlap
                for(const string& g : sGrams) {
                    if(doc2NGrams.count(g)) { flagged = true; break; }
                }

                if (flagged) {
                    // It matched! Now find the BEST matching sentence in Doc 2 for the report
                    // (This logic helps the user see WHERE it came from)
                    Node* bestMatchNode = nullptr;
                    int maxOverlap = 0;
                    bool exactFound = false;

                    Node* inner = doc2.head;
                    while(inner) {
                        if (inner->sentence == curr->sentence) {
                            exactFound = true;
                            bestMatchNode = inner;
                            break; 
                        }
                        // Count shared 3-grams to find best partial match
                        set<string> iGrams = utils.generateNGrams(inner->sentence, 3);
                        int overlap = 0;
                        for(const string& sg : sGrams) if(iGrams.count(sg)) overlap++;
                        
                        if(overlap > maxOverlap) {
                            maxOverlap = overlap;
                            bestMatchNode = inner;
                        }
                        inner = inner->next;
                    }

                    if (bestMatchNode) {
                        MatchPair pair;
                        pair.sourceSentence = curr->sentence;
                        pair.matchedSentence = bestMatchNode->sentence;
                        pair.matchType = exactFound ? "[EXACT COPY]" : "[PARTIAL MATCH]";
                        pair.score = exactFound ? 100.0 : 80.0; // Estimate for sorting
                        report.details.push_back(pair);
                    }
                }
                curr = curr->next;
            }

            // Global Jaccard Score Calculation
            set<string> set1;
            curr = doc1.head;
            while(curr) {
                set<string> g = utils.generateNGrams(curr->sentence, 3);
                set1.insert(g.begin(), g.end());
                curr = curr->next;
            }
            vector<string> intersection;
            set_intersection(set1.begin(), set1.end(), doc2NGrams.begin(), doc2NGrams.end(), back_inserter(intersection));
            double unionSize = set1.size() + doc2NGrams.size() - intersection.size();
            report.similarityScore = (unionSize > 0) ? (intersection.size() / unionSize) * 100.0 : 0.0;
        }
        
        // --- MODE 2: REPHRASING (Keyword Jaccard) ---
        else {
            int flaggedSentences = 0;
            int totalSentences = doc1.size();
            
            Node* outer = doc1.head;
            while(outer) {
                set<string> s1 = utils.getKeywords(outer->sentence);
                
                double bestSim = 0.0;
                string bestMatchStr = "";
                
                Node* inner = doc2.head;
                while(inner) {
                    set<string> s2 = utils.getKeywords(inner->sentence);
                    
                    vector<string> inter;
                    set_intersection(s1.begin(), s1.end(), s2.begin(), s2.end(), back_inserter(inter));
                    
                    double u = s1.size() + s2.size() - inter.size();
                    double sim = (u > 0) ? (inter.size() / u) * 100.0 : 0.0;
                    
                    if (sim > bestSim) {
                        bestSim = sim;
                        bestMatchStr = inner->sentence;
                    }
                    inner = inner->next;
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
};

// GLOBAL BUFFER (CRASH FIX)
static string reportBuffer;

extern "C" {
    __declspec(dllexport) const char* GetAnalysisReport(const char* path1, const char* path2, int mode) {
        string p1(path1);
        string p2(path2);
        
        TextUtils utils;
        LinkedList doc1, doc2;
        
        // This will now handle PDF correctly by calling file_converter.py
        string t1 = utils.readFile(p1);
        string t2 = utils.readFile(p2);
        
        if(t1.empty() || t2.empty()) return "0.0|Error: Could not read files.";
        
        utils.tokenizeAndStore(t1, doc1);
        utils.tokenizeAndStore(t2, doc2);
        
        PlagiarismDetector detector;
        Report report = detector.analyze(doc1, doc2, mode);
        
        stringstream ss;
        ss << fixed << setprecision(2) << report.similarityScore << "|"; 
        
        if (report.details.empty()) {
            ss << "No matching sentences found. Content appears unique.";
        } else {
            int count = 1;
            for (const auto& match : report.details) {
                ss << "MATCH #" << count++ << " [" << match.matchType << "] (" << (int)match.score << "%)\n";
                ss << "Doc 1: \"" << match.sourceSentence << "\"\n";
                ss << "Doc 2: \"" << match.matchedSentence << "\"\n";
                ss << "------------------------------------------------\n";
            }
        }
        reportBuffer = ss.str();
        return reportBuffer.c_str(); 
    }

    __declspec(dllexport) double CalculateAIScore(const char* filePath) {
        string path(filePath);
        string result = runPythonCommand("ai_detector.py", path);
        try {
            if(result.empty()) return 0.0;
            return stod(result);
        } catch(...) { return 0.0; }
    }
}