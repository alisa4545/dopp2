#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <climits>

using namespace std;

struct Bill {
    int value;
    int count;
};

int getNumber(const string& s, size_t& pos) {
    while (pos < s.size() && (s[pos] < '0' || s[pos] > '9')) {
        pos++;
    }
    if (pos >= s.size()) return -1;

    int num = 0;
    while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9') {
        num = num * 10 + (s[pos] - '0');
        pos++;
    }
    return num;
}

string getStringValue(const string& s, size_t& pos) {
    while (pos < s.size() && s[pos] != '"') pos++;
    if (pos >= s.size()) return "";
    pos++;
    string result;
    while (pos < s.size() && s[pos] != '"') {
        result += s[pos];
        pos++;
    }
    pos++;
    return result;
}

vector<vector<int>> allSets;
vector<int> current;
vector<Bill> wallet;

void searchSets(int idx, int remaining) {
    if (remaining == 0) {
        allSets.push_back(current);
        return;
    }
    if (idx >= (int)wallet.size()) return;

    int maxTake = min(wallet[idx].count, remaining / wallet[idx].value);
    for (int take = 0; take <= maxTake; take++) {
        current[idx] = take;
        searchSets(idx + 1, remaining - take * wallet[idx].value);
    }
    current[idx] = 0;
}

int main() {
    ifstream inFile("input.json");
    if (!inFile.is_open()) {
        ofstream outFile("dispense.json");
        outFile << "[\n";
        outFile << " {\n";
        outFile << "  \"dispense\": []\n";
        outFile << " }\n";
        outFile << "]";
        outFile.close();
        return 1;
    }

    string text;
    string line;
    while (getline(inFile, line)) {
        text += line;
    }
    inFile.close();
    size_t walletPos = text.find("\"wallet\"");
    if (walletPos != string::npos) {
        size_t bracketStart = text.find('[', walletPos);
        if (bracketStart != string::npos) {
            size_t i = bracketStart;
            while (i < text.size()) {
                while (i < text.size() && text[i] != '[') i++;
                if (i >= text.size()) break;
                i++;

                int value = getNumber(text, i);
                if (value == -1) break;

                while (i < text.size() && text[i] != ',') i++;
                i++;

                int count = getNumber(text, i);
                if (count == -1) break;

                wallet.push_back({ value, count });
            }
        }
    }

    int amount = 0;
    size_t amountPos = text.find("\"amount\"");
    if (amountPos != string::npos) {
        size_t colonPos = text.find(':', amountPos);
        if (colonPos != string::npos) {
            size_t numPos = colonPos + 1;
            amount = getNumber(text, numPos);
        }
    }

    string strategy = "";
    size_t stratPos = text.find("\"strategy\"");
    if (stratPos != string::npos) {
        size_t colonPos = text.find(':', stratPos);
        if (colonPos != string::npos) {
            size_t quotePos = colonPos + 1;
            strategy = getStringValue(text, quotePos);
        }
    }

    if (wallet.empty() || amount == 0 || strategy.empty()) {
        ofstream outFile("dispense.json");
        outFile << "[\n";
        outFile << " {\n";
        outFile << "  \"dispense\": []\n";
        outFile << " }\n";
        outFile << "]";
        outFile.close();
        return 1;
    }

    sort(wallet.begin(), wallet.end(), [](const Bill& a, const Bill& b) {
        return a.value < b.value;
        });

    allSets.clear();
    current.assign(wallet.size(), 0);
    searchSets(0, amount);

    vector<Bill> result;

    if (allSets.empty()) {
        result = {};
    }
    else if (strategy == "MAX") {
        int bestIdx = 0;
        int bestScore = -1;
        for (size_t s = 0; s < allSets.size(); s++) {
            int score = 0;
            for (size_t j = 0; j < wallet.size(); j++) {
                score += allSets[s][j] * wallet[j].value;
            }
            if (score > bestScore) {
                bestScore = score;
                bestIdx = s;
            }
        }
        for (size_t j = 0; j < wallet.size(); j++) {
            if (allSets[bestIdx][j] > 0) {
                result.push_back({ wallet[j].value, allSets[bestIdx][j] });
            }
        }
    }
    else if (strategy == "MIN") {
        int bestIdx = 0;
        double bestScore = -1;
        for (size_t s = 0; s < allSets.size(); s++) {
            double score = 0;
            for (size_t j = 0; j < wallet.size(); j++) {
                score += allSets[s][j] * (1.0 / wallet[j].value);
            }
            if (score > bestScore) {
                bestScore = score;
                bestIdx = s;
            }
        }
        for (size_t j = 0; j < wallet.size(); j++) {
            if (allSets[bestIdx][j] > 0) {
                result.push_back({ wallet[j].value, allSets[bestIdx][j] });
            }
        }
    }
    else if (strategy == "UNIFORM") {
        int bestIdx = 0;
        int bestDiff = INT_MAX;
        for (size_t s = 0; s < allSets.size(); s++) {
            int maxCnt = 0;
            int minCnt = INT_MAX;
            for (size_t j = 0; j < wallet.size(); j++) {
                int cnt = allSets[s][j];
                if (cnt > maxCnt) maxCnt = cnt;
                if (cnt < minCnt) minCnt = cnt;
            }
            if (minCnt == INT_MAX) minCnt = 0;
            int diff = maxCnt - minCnt;
            if (diff < bestDiff) {
                bestDiff = diff;
                bestIdx = s;
            }
        }
        for (size_t j = 0; j < wallet.size(); j++) {
            if (allSets[bestIdx][j] > 0) {
                result.push_back({ wallet[j].value, allSets[bestIdx][j] });
            }
        }
    }

    ofstream outFile("dispense.json");
    if (!outFile.is_open()) {
        return 1;
    }

    outFile << "[\n";
    outFile << " {\n";
    outFile << "  \"dispense\": [";

    for (size_t j = 0; j < result.size(); j++) {
        if (j > 0) outFile << ", ";
        outFile << "[" << result[j].value << ", " << result[j].count << "]";
    }

    outFile << "]\n";
    outFile << " }\n";
    outFile << "]";

    outFile.close();

    return 0;
}