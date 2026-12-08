#include <bits/stdc++.h>
using namespace std;
using ll = long long;

const int MAXN = 505;
int N;
ll L0, B;
ll O[MAXN], pin[MAXN], pout[MAXN];
double Q = 0, S[MAXN][MAXN], R[MAXN][MAXN];
int l[MAXN], r[MAXN], derece[MAXN];
vector<int> graph[MAXN];
vector<pair<int, int>> edges;
mt19937 rng(42);

// Sıralama, öncelik ve pozisyon kurallarına uyuyor mu?
// Bütçeyi ayrıca kontrol edeceğiz.
bool gecerliSira(const vector<int>& p) {
    int pos[MAXN];
    for (int i = 1; i <= N; i++) {
        int a = p[i];
        if (i < l[a] || i > r[a]) return false;
        pos[a] = i;
    }
    for (auto [u, v] : edges)
        if (pos[u] >= pos[v]) return false;
    return true;
}

// Sıralamanın maliyetini hesapla.
ll maliyet(const vector<int>& p) {
    ll T = L0, cost = 0;
    for (int i = 1; i <= N; i++) {
        int a = p[i];
        cost += pin[a] * T + pout[a] * O[a];
        T += O[a];
    }
    return cost;
}

// Gerçek puanın logaritması (sabit çarpanları çıkardık).
double puan(const vector<int>& p, ll cost) {
    double G = 0, E = 0;
    for (int i = 1; i < N; i++) {
        G += S[p[i]][p[i + 1]];
        E += R[p[i]][p[i + 1]];
    }
    if (Q + G == 0) return -1e100;
    return log(Q + G) - double(cost) / B - 0.002 * E;
}

// Topological Sort ile pozisyon sınırlarını daralt.
void sinirlariDaralt() {
    queue<int> q;
    vector<int> topo;
    vector<int> d(derece, derece + N + 1);
    for (int i = 1; i <= N; i++)
        if (d[i] == 0) q.push(i);
    while (!q.empty()) {
        int u = q.front(); q.pop();
        topo.push_back(u);
        for (int v : graph[u]) {
            l[v] = max(l[v], l[u] + 1);
            if (--d[v] == 0) q.push(v);
        }
    }
    reverse(topo.begin(), topo.end());
    for (int u : topo)
        for (int v : graph[u])
            r[u] = min(r[u], r[v] - 1);
}

// Greedy: önce son pozisyonu daha yakın olan ajanı seç.
// Eşitlikte O / pin oranı küçük olanı seçerek maliyeti azalt.
vector<int> baslangic(bool rastgele = false) {
    vector<int> p(1, 0), d(derece, derece + N + 1);
    bool used[MAXN] = {};
    for (int k = 1; k <= N; k++) {
        int sec = -1;
        double enIyi = 1e100;
        for (int i = 1; i <= N; i++) {
            if (used[i] || d[i] || k < l[i] || k > r[i]) continue;
            double key = rastgele ? double(rng()) : double(O[i]) / pin[i];
            if (sec == -1 || r[i] < r[sec] ||
                (r[i] == r[sec] && key < enIyi)) {
                sec = i;
                enIyi = key;
            }
        }
        if (sec == -1) return {};
        p.push_back(sec);
        used[sec] = true;
        for (int v : graph[sec]) d[v]--;
    }
    return p;
}

void yazdir(const vector<int>& p) {
    for (int i = 1; i <= N; i++)
        cout << p[i] << (i == N ? '\n' : ' ');
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    auto start = chrono::steady_clock::now();

    cin >> N >> L0 >> B;
    for (int i = 1; i <= N; i++) {
        double q;
        cin >> q >> O[i] >> pin[i] >> pout[i];
        Q += q;
    }
    for (int i = 1; i <= N; i++)
        for (int j = 1; j <= N; j++) cin >> S[i][j];
    for (int i = 1; i <= N; i++)
        for (int j = 1; j <= N; j++) cin >> R[i][j];
    int M; cin >> M;
    while (M--) {
        int u, v; cin >> u >> v;
        graph[u].push_back(v);
        edges.push_back({u, v});
        derece[v]++;
    }
    for (int i = 1; i <= N; i++) cin >> l[i] >> r[i];

    if (N == 1) { cout << 1 << '\n'; return 0; }
    sinirlariDaralt();
    vector<int> best;
    double bestPuan = -1e200;

    // Küçük N için bütün permütasyonları dene.
    if (N <= 8) {
        vector<int> p(N + 1);
        iota(p.begin(), p.end(), 0);
        do {
            if (!gecerliSira(p)) continue;
            ll c = maliyet(p);
            if (c > B) continue;
            double f = puan(p, c);
            if (best.empty() || f > bestPuan) best = p, bestPuan = f;
        } while (next_permutation(p.begin() + 1, p.end()));
        yazdir(best);
        return 0;
    }

    // Birkaç farklı greedy sıralama dene; en ucuzundan başla.
    vector<int> p = baslangic();
    if (p.empty()) return 0;
    ll cost = maliyet(p);
    for (int t = 0; t < 20; t++) {
        auto a = baslangic(true);
        if (!a.empty() && maliyet(a) < cost) p = a, cost = maliyet(a);
    }
    vector<int> enUcuz = p;
    ll minCost = cost;
    double f = puan(p, cost);
    if (cost <= B) best = p, bestPuan = f;

    // Simulated Annealing: süre bitene kadar yeni sıralamalar dene.
    const double LIMIT = 4.4;
    uniform_real_distribution<double> random01(0.0, 1.0);
    while (true) {
        double sure = chrono::duration<double>(chrono::steady_clock::now() - start).count();
        if (sure >= LIMIT) break;
        auto aday = p;
        int a = 1 + rng() % N, b;
        if (rng() % 2) b = min(N, a + 1 + int(rng() % 12));
        else b = 1 + rng() % N;
        if (a == b) continue;
        if (a > b) swap(a, b);

        // Ya iki ajanı değiştir ya da komşu iki bloğun yerini değiştir.
        if (rng() % 3 == 0) swap(aday[a], aday[b]);
        else {
            int uzunluk = min(b - a, 1 + int(rng() % 3));
            int orta = rng() % 2 ? a + uzunluk : b + 1 - uzunluk;
            rotate(aday.begin() + a, aday.begin() + orta, aday.begin() + b + 1);
        }
        if (!gecerliSira(aday)) continue;
        ll yeniCost = maliyet(aday);
        if (yeniCost < minCost) minCost = yeniCost, enUcuz = aday;

        bool butceAsildi = cost > B;
        // Bütçeye bir kere girdikten sonra tekrar bütçeyi aşma.
        if (!butceAsildi && yeniCost > B) continue;
        double yeniF = puan(aday, yeniCost);
        double fark = butceAsildi ? double(cost - yeniCost) / B : yeniF - f;

        // Bütçenin altındaysak puanı, üstündeysek maliyeti iyileştir.
        if (yeniCost <= B && (best.empty() || yeniF > bestPuan))
            best = aday, bestPuan = yeniF;
        double T0 = butceAsildi ? 0.02 : 0.6 / N;
        double T = T0 * pow(0.001, sure / LIMIT);
        // İyi hamleleri, bazen de kötü hamleleri kabul et.
        if (fark >= 0 || random01(rng) < exp(fark / T)) {
            p = aday;
            cost = yeniCost;
            f = yeniF;
        }
    }

    // Bütçeye uygun çözüm bulunamadıysa en ucuz sıralama kalır.
    // Bu son durumda çıktı bütçeyi aşabilir (0 puan riski).
    yazdir(best.empty() ? enUcuz : best);
}
