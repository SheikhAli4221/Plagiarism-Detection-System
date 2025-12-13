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
            cout << "4. Exit\nChoice: ";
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
        else if (choice == 4 || (!filesLoaded && choice == 2)) {
            cout << "Exiting...\n"; break;
        }
    }
    return 0;
}

/*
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
    // Hardcoded set of common "Stop Words" to ignore in Mode 2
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

    // New Helper: Extracts only meaningful words (non-stop-words)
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

    // Helper: Generate N-Grams (Strict Mode Only)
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
// 4. DETECTION LOGIC
// =========================================================
// =========================================================
// 4. DETECTION LOGIC (FIXED)
// =========================================================
struct Report {
    double similarityScore;
    LinkedList matchedItems;
    int modeUsed; // 1 = Strict, 2 = Rephrasing
};

class PlagiarismDetector {
    TextUtils utils;

public:
    Report analyze(LinkedList& doc1, LinkedList& doc2, int mode) {
        Report report;
        report.modeUsed = mode;
        
        // --- MODE 1: STRICT (Lazy Copying / 3-Grams) ---
        if (mode == 1) {
            // Step 1: Build a Fast Lookup Set for Doc 2's 3-grams
            set<string> doc2NGrams;
            Node* curr = doc2.head;
            while (curr) {
                set<string> g = utils.generateNGrams(curr->sentence, 3);
                doc2NGrams.insert(g.begin(), g.end());
                curr = curr->next;
            }

            // Step 2: Check Doc 1 Sentences against that Set
            int totalNGrams = 0;
            int matchedNGrams = 0;
            
            curr = doc1.head;
            while (curr) {
                // Generate this sentence's 3-grams
                set<string> sentenceGrams = utils.generateNGrams(curr->sentence, 3);
                
                if (!sentenceGrams.empty()) {
                    totalNGrams += sentenceGrams.size();
                    
                    // Count how many of these exist in Doc 2
                    int overlapCount = 0;
                    for (const string& g : sentenceGrams) {
                        if (doc2NGrams.count(g)) overlapCount++;
                    }
                    matchedNGrams += overlapCount;

                    // --- THE FIX: Report the FULL SENTENCE, not the chunk ---
                    // If we found overlapping 3-grams, or if it's an exact match
                    bool isExactMatch = false;
                    
                    // Quick check for exact sentence match (User loved this feature)
                    Node* temp2 = doc2.head;
                    while(temp2) {
                        if (temp2->sentence == curr->sentence) {
                            isExactMatch = true;
                            break;
                        }
                        temp2 = temp2->next;
                    }

                    if (isExactMatch) {
                        report.matchedItems.addSentence(curr->sentence + " [EXACT COPY]");
                    }
                    else if (overlapCount > 0) {
                        // It's not exact, but it has matching parts (chunks)
                        // We print the WHOLE sentence so the user sees context
                        report.matchedItems.addSentence(curr->sentence + " [PARTIAL MATCH]");
                    }
                }
                curr = curr->next;
            }

            // Jaccard Calculation based on the N-Grams we counted
            // (Simplified Jaccard approximation for speed and readability logic)
            // Actual Jaccard = Intersection / Union
            // Here we use a Weighted approach for the score based on the count we just did
            
            // Re-calculate precise Union for the score math
            set<string> set1;
            curr = doc1.head;
            while(curr) {
                set<string> g = utils.generateNGrams(curr->sentence, 3);
                set1.insert(g.begin(), g.end());
                curr = curr->next;
            }
            
            // Intersection is already implicitly doc2NGrams intersect set1
            vector<string> intersection;
            set_intersection(set1.begin(), set1.end(), doc2NGrams.begin(), doc2NGrams.end(), back_inserter(intersection));
            
            double unionSize = set1.size() + doc2NGrams.size() - intersection.size();
            report.similarityScore = (unionSize > 0) ? (intersection.size() / unionSize) * 100.0 : 0.0;
        }
        
        // --- MODE 2: REPHRASING (Sentence-by-Sentence Keyword Jaccard) ---
        else {
            int flaggedSentences = 0;
            int totalSentences = doc1.size();
            
            Node* outer = doc1.head;
            while(outer) {
                set<string> s1 = utils.getKeywords(outer->sentence);
                
                double bestSim = 0.0;
                string bestMatch = "";
                
                Node* inner = doc2.head;
                while(inner) {
                    set<string> s2 = utils.getKeywords(inner->sentence);
                    
                    vector<string> inter;
                    set_intersection(s1.begin(), s1.end(), s2.begin(), s2.end(), back_inserter(inter));
                    
                    double u = s1.size() + s2.size() - inter.size();
                    double sim = (u > 0) ? (inter.size() / u) * 100.0 : 0.0;
                    
                    if (sim > bestSim) {
                        bestSim = sim;
                        bestMatch = inner->sentence;
                    }
                    inner = inner->next;
                }
                
                if (bestSim > 23.0) {
                    flaggedSentences++;
                    report.matchedItems.addSentence(outer->sentence + " [Rephrased Match]");
                }
                
                outer = outer->next;
            }
            
            report.similarityScore = (totalSentences > 0) ? ((double)flaggedSentences / totalSentences) * 100.0 : 0.0;
        }

        return report;
    }
};

// =========================================================
// 5. MAIN EXECUTION (Updated Display)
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
        cout << "      SMART PLAGIARISM DETECTOR (V4)        \n";
        cout << "============================================\n";

        if (!filesLoaded) {
            cout << "1. Load Files\n2. Exit\nChoice: ";
        } else {
            cout << "1. Load NEW Files\n";
            cout << "2. Run Mode 1: STRICT (3-Gram check - Exact/Lazy Copies)\n";
            cout << "3. Run Mode 2: REPHRASING (Keyword check - Scrambled words)\n";
            cout << "4. Exit\nChoice: ";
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

            if (mode == 1) {
                 if (result.similarityScore > 20.0) cout << "VERDICT: [PLAGIARISM] (Lazy Copying Detected)\n";
                 else cout << "VERDICT: [SAFE] (Content seems unique)\n";
            } else {
                 if (result.similarityScore > 40.0) cout << "VERDICT: [PLAGIARISM] (Heavy Rephrasing Detected)\n";
                 else cout << "VERDICT: [SAFE] (Topics differ)\n";
            }

            cout << "\n--- FLAGGED SENTENCES (Source Document) ---\n";
            if (result.matchedItems.head) {
                Node* curr = result.matchedItems.head;
                int count = 1;
                // We use a simple vector to avoid printing duplicates in the console list
                vector<string> printed;
                
                while (curr && count <= 20) {
                    // Check for duplicates
                    bool alreadyPrinted = false;
                    for(string s : printed) if(s == curr->sentence) alreadyPrinted = true;
                    
                    if (!alreadyPrinted) {
                        cout << count++ << ". " << curr->sentence << "\n";
                        printed.push_back(curr->sentence);
                    }
                    curr = curr->next;
                }
                if (curr) cout << "... (and more)\n";
            } else {
                cout << "(No suspicious sentences found)\n";
            }
            cout << "\nPress Enter to return to menu..."; cin.ignore(); cin.get();
        }
        else if (choice == 4 || (!filesLoaded && choice == 2)) {
            cout << "Exiting...\n"; break;
        }
    }
    return 0;
}
*/

/* ALMOST PERFECT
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
    // Hardcoded set of common "Stop Words" to ignore in Mode 2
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

    // New Helper: Extracts only meaningful words (non-stop-words)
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

    // Helper: Generate N-Grams (Strict Mode Only)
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
// 4. DETECTION LOGIC
// =========================================================
struct Report {
    double similarityScore;
    LinkedList matchedItems;
    int modeUsed; // 1 = Strict, 2 = Rephrasing
};

class PlagiarismDetector {
    TextUtils utils;

public:
    Report analyze(LinkedList& doc1, LinkedList& doc2, int mode) {
        Report report;
        report.modeUsed = mode;
        
        // --- MODE 1: STRICT (Lazy Copying / 3-Grams) ---
        if (mode == 1) {
            set<string> set1, set2;
            Node* curr = doc1.head;
            while (curr) {
                set<string> g = utils.generateNGrams(curr->sentence, 3);
                set1.insert(g.begin(), g.end());
                curr = curr->next;
            }
            curr = doc2.head;
            while (curr) {
                set<string> g = utils.generateNGrams(curr->sentence, 3);
                set2.insert(g.begin(), g.end());
                curr = curr->next;
            }

            vector<string> intersection;
            set_intersection(set1.begin(), set1.end(), set2.begin(), set2.end(), back_inserter(intersection));

            double unionSize = set1.size() + set2.size() - intersection.size();
            report.similarityScore = (unionSize > 0) ? (intersection.size() / unionSize) * 100.0 : 0.0;
            for (auto& s : intersection) report.matchedItems.addSentence(s);
        }
        
        // --- MODE 2: REPHRASING (Sentence-by-Sentence Keyword Jaccard) ---
        else {
            int flaggedSentences = 0;
            int totalSentences = doc1.size();
            
            Node* outer = doc1.head;
            while(outer) {
                set<string> s1 = utils.getKeywords(outer->sentence); // Get meaningful words only
                
                double bestSim = 0.0;
                string bestMatch = "";
                
                Node* inner = doc2.head;
                while(inner) {
                    set<string> s2 = utils.getKeywords(inner->sentence);
                    
                    vector<string> inter;
                    set_intersection(s1.begin(), s1.end(), s2.begin(), s2.end(), back_inserter(inter));
                    
                    double u = s1.size() + s2.size() - inter.size();
                    double sim = (u > 0) ? (inter.size() / u) * 100.0 : 0.0;
                    
                    if (sim > bestSim) {
                        bestSim = sim;
                        bestMatch = inner->sentence;
                    }
                    inner = inner->next;
                }
                
                // THRESHOLD: If keywords overlap by > 23%, Counting as potential same topic
                if (bestSim > 23.0) {
                    flaggedSentences++;
                    report.matchedItems.addSentence(outer->sentence + " [Match: " + bestMatch + "]");
                }
                
                outer = outer->next;
            }
            
            report.similarityScore = (totalSentences > 0) ? ((double)flaggedSentences / totalSentences) * 100.0 : 0.0;
        }

        return report;
    }
};

// =========================================================
// 5. MAIN EXECUTION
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
        cout << "      SMART PLAGIARISM DETECTOR (V3)        \n";
        cout << "============================================\n";

        if (!filesLoaded) {
            cout << "1. Load Files\n2. Exit\nChoice: ";
        } else {
            cout << "1. Load NEW Files\n";
            cout << "2. Run Mode 1: STRICT (Finds exact copies, ignores edits)\n";
            cout << "3. Run Mode 2: REPHRASING (Finds similar meanings, ignores stop words)\n";
            cout << "4. Exit\nChoice: ";
            cout<<"\nPlease use the Rephrasing mode carefully and manually review the results\n for evaluation if high plagiarism detected!\n";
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
            
            // Mode 1 = Strict, Mode 2 = Rephrasing
            int mode = (choice == 2) ? 1 : 2; 

            cout << "\nAnalyzing... (This might take a moment)\n";
            Report result = detector.analyze(doc1, doc2, mode);

            cout << "\n--------------------------------------------\n";
            cout << "              FINAL REPORT                  \n";
            cout << "--------------------------------------------\n";
            cout << "Mode: " << ((mode == 1) ? "STRICT (3-Gram)" : "REPHRASING (Keyword Jaccard)") << endl;
            cout << "Similarity Score: " << fixed << setprecision(2) << result.similarityScore << "%\n";

            if (mode == 1) {
                 if (result.similarityScore > 20.0) cout << "VERDICT: [PLAGIARISM] (Lazy Copying Detected)\n";
                 else cout << "VERDICT: [SAFE] (No exact sequences found)\n";
            } else {
                 if (result.similarityScore > 40.0)
                 { 
                    cout << "VERDICT: [PLAGIARISM] (Significant content overlap detected)\n";
                 cout<<" - Please manually overview the content to make final decision!";
                }
                 else cout << "VERDICT: [SAFE] (Topics may differ or rephrasing is unique)\n";
            }

            cout << "\n--- MATCHED ITEMS ---\n";
            if (result.matchedItems.head) {
                Node* curr = result.matchedItems.head;
                int count = 1;
                set<string> printed;
                while (curr && count <= 15) {
                    if (!printed.count(curr->sentence)) {
                        cout << count++ << ". " << curr->sentence << "\n";
                        printed.insert(curr->sentence);
                    }
                    curr = curr->next;
                }
                if (curr) cout << "... (and more)\n";
            } else {
                cout << "(No significant matches found)\n";
            }
            cout << "\nPress Enter to return to menu..."; cin.ignore(); cin.get();
        }
        else if (choice == 4 || (!filesLoaded && choice == 2)) {
            cout << "Exiting...\n"; break;
        }
    }
    return 0;
}
*/

/*#include <iostream>
#include <windows.h>
#include <commdlg.h>
#include <string>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <regex>
#include <vector>
#include <set>
#include <sstream>
#include <iomanip>

using namespace std;

// =========================================================
// 1. FILE SELECTOR (GUI)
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
    
    // Destructor to prevent memory leaks in the loop
    ~LinkedList() {
        clear();
    }

    void clear() {
        Node* current = head;
        while (current != nullptr) {
            Node* next = current->next;
            delete current;
            current = next;
        }
        head = nullptr;
    }

    void addSentence(string text) {
        if (text.length() < 3) return; // Skip tiny noise
        
        // Clean leading spaces
        size_t first = text.find_first_not_of(" ");
        if (string::npos == first) return;
        string cleaned = text.substr(first);

        Node* newNode = new Node(cleaned);
        if (!head) head = newNode;
        else {
            Node* temp = head;
            while (temp->next) temp = temp->next;
            temp->next = newNode;
        }
    }

    // Helper to count nodes (for statistics)
    int size() {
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
public:
    string readFile(string filePath) {
        ifstream file(filePath);
        string content = "", line;
        if (!file.is_open()) return "";
        while (getline(file, line)) content += line + " ";
        file.close();
        return content;
    }

    string cleanText(string raw) {
        string clean = "";
        for (char c : raw) {
            if (isalnum(c) || c == ' ') clean += tolower(c);
        }
        // Remove double spaces
        string finalString;
        unique_copy(clean.begin(), clean.end(), back_inserter(finalString),
                    [](char a, char b){ return isspace(a) && isspace(b); });
        return finalString;
    }

    void tokenizeAndStore(string content, LinkedList& list) {
        regex re("[.!?]+");
        sregex_token_iterator it(content.begin(), content.end(), re, -1);
        sregex_token_iterator end;

        for (; it != end; ++it) {
            string token = cleanText(it->str());
            if (token.length() > 3) list.addSentence(token);
        }
    }

    // Generate 3-word chunks (Trigrams) from a single sentence
    set<string> generateSentenceNGrams(string sentence, int n) {
        vector<string> words;
        stringstream ss(sentence);
        string w;
        while (ss >> w) words.push_back(w);

        set<string> ngrams;
        if (words.size() < n) return ngrams;

        for (size_t i = 0; i <= words.size() - n; i++) {
            string gram = "";
            for (int j = 0; j < n; j++) {
                gram += words[i + j];
                if (j < n - 1) gram += " ";
            }
            ngrams.insert(gram);
        }
        return ngrams;
    }
};

// =========================================================
// 4. DETECTION LOGIC (Algorithm)
// =========================================================

struct Report {
    double similarityScore;
    vector<string> copiedSentences;
};

class PlagiarismDetector {
    TextUtils utils;

public:
    // This function satisfies the Linked List requirement by iterating Node* pointers
    Report analyze(LinkedList& doc1, LinkedList& doc2) {
        Report report;
        
        // --- STEP 1: Global Trigram Jaccard (The "Effort" Check) ---
        // We traverse the linked lists to build the N-Gram sets
        set<string> set1, set2;
        
        Node* curr1 = doc1.head;
        while (curr1 != nullptr) {
            set<string> grams = utils.generateSentenceNGrams(curr1->sentence, 3);
            set1.insert(grams.begin(), grams.end());
            curr1 = curr1->next;
        }

        Node* curr2 = doc2.head;
        while (curr2 != nullptr) {
            set<string> grams = utils.generateSentenceNGrams(curr2->sentence, 3);
            set2.insert(grams.begin(), grams.end());
            curr2 = curr2->next;
        }

        // Calculate Intersection
        vector<string> intersection;
        set_intersection(set1.begin(), set1.end(), set2.begin(), set2.end(), back_inserter(intersection));

        double unionSize = set1.size() + set2.size() - intersection.size();
        report.similarityScore = (unionSize > 0) ? (intersection.size() / unionSize) * 100.0 : 0.0;

        // --- STEP 2: Exact Sentence Matching (For detailed proof) ---
        // O(N^2) traversal of the linked lists
        curr1 = doc1.head;
        while (curr1 != nullptr) {
            curr2 = doc2.head;
            while (curr2 != nullptr) {
                if (curr1->sentence == curr2->sentence) {
                    // Only add if it's not a tiny generic sentence
                    if (curr1->sentence.length() > 1) {
                        report.copiedSentences.push_back(curr1->sentence);
                    }
                }
                curr2 = curr2->next;
            }
            curr1 = curr1->next;
        }
        
        return report;
    }
};

// =========================================================
// 5. MAIN EXECUTION LOOP
// =========================================================
int main() {
    FileSelector selector;
    TextUtils utils;
    PlagiarismDetector detector;
    
    // Data containers
    LinkedList doc1, doc2;
    string path1, path2;
    bool filesLoaded = false;

    while (true) {
        system("cls"); // Clear console
        cout << "============================================" << endl;
        cout << "   PLAGIARISM DETECTOR (Teacher Mode)       " << endl;
        cout << "============================================" << endl;
        
        if (!filesLoaded) {
            cout << "1. Load Files" << endl;
            cout << "2. Exit" << endl;
        } else {
            cout << "1. Load NEW Files" << endl;
            cout << "2. Run Analysis on Current Files" << endl;
            cout << "3. Exit" << endl;
        }
        cout << "\nChoice: ";
        
        int choice;
        cin >> choice;

        if (choice == 1) {
            // LOAD FILES
            cout << "\n[Select Document 1]..." << endl;
            path1 = selector.selectFile();
            if (path1.empty()) continue;

            cout << "[Select Document 2]..." << endl;
            path2 = selector.selectFile();
            if (path2.empty()) continue;

            cout << "\nLoading and Tokenizing..." << endl;
            
            // Clear previous data
            doc1.clear();
            doc2.clear();

            string text1 = utils.readFile(path1);
            string text2 = utils.readFile(path2);
            
            utils.tokenizeAndStore(text1, doc1);
            utils.tokenizeAndStore(text2, doc2);
            
            filesLoaded = true;
            cout << "Files Loaded! Doc1 Sentences: " << doc1.size() << " | Doc2 Sentences: " << doc2.size() << endl;
            cout << "Press Enter to continue...";
            cin.ignore(); cin.get();
        }
        else if (choice == 2 && filesLoaded) {
            // RUN ANALYSIS
            cout << "\nCalculating 3-Gram Jaccard Similarity..." << endl;
            Report result = detector.analyze(doc1, doc2);

            cout << "\n--------------------------------------------" << endl;
            cout << "              FINAL REPORT                  " << endl;
            cout << "--------------------------------------------" << endl;
            cout << "Similarity Score: " << fixed << setprecision(2) << result.similarityScore << "%" << endl;
            
            // VERDICT LOGIC
            if (result.similarityScore > 20.0) {
                cout << "VERDICT: [PLAGIARISM DETECTED]" << endl;
                cout << "Reason: Significant overlap of exact phrasing found." << endl;
            } else {
                cout << "VERDICT: [SAFE / ORIGINAL EFFORT]" << endl;
                cout << "Reason: Structure is unique (rephrased) or content is original." << endl;
            }

            // SHOW EXACT MATCHES
            if (!result.copiedSentences.empty()) {
                cout << "\n--- COPIED SENTENCES (Exact Matches) ---" << endl;
                // Use a set to print unique ones only
                set<string> uniqueMatches(result.copiedSentences.begin(), result.copiedSentences.end());
                int count = 1;
                for (const string& s : uniqueMatches) {
                    cout << count++ << ". \"" << s << "\"" << endl;
                }
            } else {
                cout << "\n(No full sentence matches found)" << endl;
            }

            cout << "\nPress Enter to return to menu...";
            cin.ignore(); cin.get();
        }
        else if (choice == 3 || (choice == 2 && !filesLoaded)) {
            // EXIT
            cout << "Exiting..." << endl;
            break;
        }
    }

    return 0;
}
*/