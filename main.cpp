#include <iostream>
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
