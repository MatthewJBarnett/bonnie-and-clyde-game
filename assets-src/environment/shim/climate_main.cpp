#include "BCClimate.cpp"
#include <map>
#include <cstring>
// Two years of weather at five places: how often each kind happens, month by month, and a few invariants.
int main()
{
	const char* Names[] = {"clear", "cloudy", "rain", "storm", "fog", "dust", "heat", "snow"};
	const struct { const char* Name; double X, Y; } Places[] = {{"dallas", -688, 138}, {"west_dallas", -660, -825}, {"joplin", 1306, 1169}, {"gibsland", -1444, 1581}, {"boise_city", 1031, -1581}};
	double Jump = 0;
	for (auto& P : Places)
	{
		double Share[4][8] = {}, N[4] = {}, Low[4] = {99, 99, 99, 99}, High[4] = {-99, -99, -99, -99}; int Storms = 0; double Wet = 0, Snow = 0, Dust = 0, Soaked = 0, White = 0, MaxLight = 0, MinLight = 9; bool In = false; int Tornado = 0;
		for (int Day = 0; Day < 730; ++Day)
		{
			TArray<FBCPlannedFront> Plan; BCClimate::AddFronts(777, Day - 1, Plan); BCClimate::AddFronts(777, Day, Plan);
			FBCAir Last;
			for (int Q = 0; Q < 96; ++Q)
			{
				const double T = Day * 24.0 + Q * .25; TArray<FBCFrontNow> Now; FBCFrontNow F;
				for (auto& Front : Plan) if (BCClimate::Locate(Front, T, 60, F)) { Now.Add(F); Tornado += F.bTornado; }
				FBCWeatherResult R; BCClimate::Sample(777, T, P.X, P.Y, Now, {}, R);
				const int S = (DateOf(Day).GetMonth() % 12) / 3; Share[S][(int)R.Kind]++; N[S]++;
				for (double V : R.Air.Values) if (!std::isfinite(V)) { std::printf("not finite\n"); return 1; }
				if (R.Kind == EBCWeather::DustStorm) { if (!In) Storms++; In = true; } else In = false;
				Low[S] = std::min(Low[S], R.Air[EBCAir::Temperature]); High[S] = std::max(High[S], R.Air[EBCAir::Temperature]);
				BCClimate::StepGround(Wet, Snow, Dust, R.Air, Q > 26 && Q < 74, 15); Soaked += Wet > .5; White += Snow > .5; const double L = BCClimate::LightThrough(R.Air); MaxLight = std::max(MaxLight, L); MinLight = std::min(MinLight, L);
				FBCWeatherResult R2; BCClimate::Sample(777, T, P.X + 1, P.Y, Now, {}, R2); for (int I = 0; I < 8; ++I) Jump = std::max(Jump, std::abs(R.Air.Values[I] - R2.Air.Values[I]));
			}
		}
		std::printf("%-12s dust storms %d, tornado samples %d, soaked %.0f%%, white %.0f%%, light %.3f..%.2f\n", P.Name, Storms, Tornado, Soaked / 700.8, White / 700.8, MinLight, MaxLight);
		const char* Seasons[] = {"winter", "spring", "summer", "autumn"};
		for (int S = 0; S < 4; ++S) { std::printf("   %s %4.0f..%2.0f C ", Seasons[S], Low[S], High[S]); for (int K = 0; K < 8; ++K) std::printf(" %s %.0f%%", Names[K], 100 * Share[S][K] / N[S]); std::printf("\n"); }
	}
	std::printf("largest change over one metre: %.4f\n", Jump);
	for (int K = 0; K < 8; ++K) { const FBCAir& A = BCClimate::Preset((EBCWeather)K); std::printf("%s sees %.0f m, light %.2f\n", Names[K], 3.9 / BCClimate::Extinction(A), BCClimate::LightThrough(A)); }
	auto D = DateOf(0), E2 = DateOf(305), F2 = DateOf(813); std::printf("day 0 %d-%d, 305 %d-%d, 813 %d-%d\n", D.Y, D.Mo, E2.Y, E2.Mo, F2.Y, F2.Mo);
}
