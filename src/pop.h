// 定期的な跳ねの拍の計算（OBS にも Qt にも依存しない。時刻は呼び出し側が与える）
#pragma once
#include <cmath>
#include <cstdint>

struct PopParams {
	bool sync = false;        // true: OBS 全体の時計に合わせる（同期）、false: 自分の時計（別々）
	double intervalMs = 5000; // 間隔
	double delayMs = 0;       // 拍からのずらし
	double durMs = 280;       // 1回の長さ
	double size = 12;         // 大きさ（%）
	double gapMs = 60;        // 波：1文字ごとのずれ
	double jump = 25;         // 波：跳ぶ高さ（字の高さの %）
	double fontPx = 96;       // 字の高さ（px）
};

// 今が拍の始めから何 ms か。まだ最初の拍に届かない時は負。extraMs は文字ごとのずれ（波）
// 同期：nowNs を間隔で割った余りで決めるので、同じ間隔・ずらしなら必ず同じ時刻に跳ねる
// 別々：startNs（設定を変えた時）から数える
inline double popElapsedMs(const PopParams &p, uint64_t nowNs, uint64_t startNs, double extraMs = 0)
{
	const double interval = p.intervalMs > 1 ? p.intervalMs : 1;
	double t;
	if (p.sync) {
		t = (double)(nowNs % (uint64_t)(interval * 1e6)) / 1e6; // 間隔の中での位置（ns の整数で割るので誤差が出ない）
		t -= p.delayMs + extraMs;
		t = std::fmod(t, interval);
		if (t < 0)
			t += interval;
		return t;
	}
	t = (double)(nowNs - startNs) / 1e6 - p.delayMs - extraMs;
	if (t < 0)
		return -1;
	return std::fmod(t, interval);
}

// 拡大率：1 → 1+size% → 1-size%×0.25 → 1（既定 12% で Web 版の 1→1.12→0.97→1）
inline float popScale(double elapsedMs, const PopParams &p)
{
	if (elapsedMs < 0 || elapsedMs >= p.durMs)
		return 1.0f;
	const double pk = 1.0 + p.size / 100.0, lo = 1.0 - p.size / 100.0 * 0.25;
	const double k[4] = {1.0, pk, lo, 1.0};
	const double x = elapsedMs / p.durMs * 3;
	const int i = (int)x;
	double f = x - i;
	f = 1 - (1 - f) * (1 - f);
	return (float)(k[i] + (k[i + 1] - k[i]) * f);
}

// 波で上へ跳ぶ量（0〜1。字の高さ×jump% を掛けて使う）
inline float popLift(double elapsedMs, const PopParams &p)
{
	if (elapsedMs < 0 || elapsedMs >= p.durMs)
		return 0.0f;
	return (float)std::sin(3.14159265358979 * elapsedMs / p.durMs);
}
