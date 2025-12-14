// PlagiarismLib.cpp - Compile this as a DLL
#include <iostream>
#include <string>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <regex>
#include <set>
#include <vector>
#include <windows.h> // For System commands

using namespace std;

// ==========================================
// 1. DATA STRUCTURES
// ==========================================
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

// ==========================================
// 2. TEXT UTILITIES
// ==========================================
class TextUtils {
    set<string> stopWords = {"the", "is", "at", "which", "on", "in", "a", "an", "and", "or", "to", "of", "for", "with", "as", "by", "that", "this", "it", "be", "are", "was", "from"};

public:
    string readFile(const string& path) {
        string extension = "";
        size_t dotPos = path.find_last_of(".");
        if (dotPos != string::npos) {
            extension = path.substr(dotPos);
            for (auto & c: extension) c = tolower(c);
        }

        // TEXT FILES (Fast)
        if (extension == ".txt") {
            ifstream file(path);
            string content = "", line;
            if (!file.is_open()) return "";
            while (getline(file, line)) content += line + " ";
            file.close();
            return content;
        }
        
        // PDF / DOCX (Python Bridge)
        else if (extension == ".pdf" || extension == ".docx") {
            // SILENT OPERATION (No cout)
            string command = "python file_converter.py \"" + path + "\" > nul 2> nul";
            system(command.c_str());

            ifstream tempFile("temp_read.txt");
            string content = "", line;
            if (tempFile.is_open()) {
                while (getline(tempFile, line)) content += line + " ";
                tempFile.close();
                remove("temp_read.txt"); 
                return content;
            } else {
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

// ==========================================
// 3. CORE LOGIC
// ==========================================
struct MatchPair {
    string sourceSentence;
    string matchedSentence;
    string matchType;
    double score;
};

struct Report {
    double similarityScore;
    vector<MatchPair> details;
    int modeUsed;
};

class PlagiarismDetector {
    TextUtils utils;

public:
    Report analyze(LinkedList& doc1, LinkedList& doc2, int mode) {
        Report report;
        report.modeUsed = mode;
        report.similarityScore = 0.0;

        // --- MODE 1: STRICT ---
        if (mode == 1) {
            set<string> doc2NGrams;
            Node* curr = doc2.head;
            while (curr) {
                set<string> g = utils.generateNGrams(curr->sentence, 3);
                doc2NGrams.insert(g.begin(), g.end());
                curr = curr->next;
            }

            curr = doc1.head;
            int sentencesWithOverlap = 0; 

            while (curr) {
                set<string> sGrams = utils.generateNGrams(curr->sentence, 3);
                bool flagged = false;
                for(const string& g : sGrams) {
                    if(doc2NGrams.count(g)) { flagged = true; break; }
                }

                if (flagged) {
                    sentencesWithOverlap++; 
                }
                curr = curr->next;
            }

            int totalSentences = doc1.size();
            report.similarityScore = (totalSentences > 0) 
                ? ((double)sentencesWithOverlap / totalSentences) * 100.0 
                : 0.0;
        }
        
        // --- MODE 2: REPHRASING ---
        else {
            int flaggedSentences = 0;
            int totalSentences = doc1.size();

            vector<pair<string, set<string>>> doc2Cache; 
            Node* curr2 = doc2.head;
            while(curr2) {
                doc2Cache.push_back({curr2->sentence, utils.getKeywords(curr2->sentence)});
                curr2 = curr2->next;
            }

            Node* outer = doc1.head;
            while(outer) {
                set<string> s1 = utils.getKeywords(outer->sentence);
                double bestSim = 0.0;
                
                for(const auto& entry : doc2Cache) {
                    const set<string>& s2 = entry.second;
                    vector<string> inter;
                    set_intersection(s1.begin(), s1.end(), s2.begin(), s2.end(), back_inserter(inter));
                    
                    double u = s1.size() + s2.size() - inter.size();
                    double sim = (u > 0) ? (inter.size() / u) * 100.0 : 0.0;
                    if (sim > bestSim) bestSim = sim;
                }
                
                if (bestSim > 30.0) flaggedSentences++;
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