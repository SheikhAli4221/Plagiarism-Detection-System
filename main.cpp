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
        ofn.lpstrFilter = "Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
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
        ifstream file(path);
        string content = "", line;
        if (!file.is_open()) return "";
        while (getline(file, line)) content += line + " ";
        file.close();
        return content;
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

// ==========================================
// 4. EXPORTED FUNCTIONS (DLL INTERFACE)
// ==========================================

// Helper to run python command hiddenly
string runPythonCommand(string script, string arg) {
    // 2> nul Hides errors, > temp_output.txt captures output
    string command = "python " + script + " \"" + arg + "\" > temp_output.txt 2> nul";
    system(command.c_str());
    
    ifstream file("temp_output.txt");
    string content, line;
    if(file.is_open()) {
        while(getline(file, line)) content += line;
        file.close();
    }
    return content;
}

extern "C" {
    // 1. PLAGIARISM CHECK (Mode 1 & 2)
    __declspec(dllexport) double CalculateSimilarity(const char* path1, const char* path2, int mode) {
        string p1(path1);
        string p2(path2);
        
        TextUtils utils;
        LinkedList doc1, doc2;
        
        string t1 = utils.readFile(p1);
        string t2 = utils.readFile(p2);
        
        // Safety check: if files failed to read
        if(t1.empty() || t2.empty()) return 0.0;
        
        utils.tokenizeAndStore(t1, doc1);
        utils.tokenizeAndStore(t2, doc2);
        
        PlagiarismDetector detector;
        Report report = detector.analyze(doc1, doc2, mode);
        
        return report.similarityScore;
    }

    // 2. AI CHECK (Mode 4)
    __declspec(dllexport) double CalculateAIScore(const char* filePath) {
        string path(filePath);
        
        // Ensure ai_detector.py is in the bin/Debug folder of WPF
        string result = runPythonCommand("ai_detector.py", path);
        
        try {
            if(result.empty()) return 0.0;
            return stod(result);
        } catch(...) {
            return 0.0;
        }
    }
}