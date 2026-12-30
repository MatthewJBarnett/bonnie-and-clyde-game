#include "BCAlmanac.cpp"
int main()
{
	int Y, M, D, H, Mi;
	while (std::scanf("%d %d %d %d %d", &Y, &M, &D, &H, &Mi) == 5)
	{
		const FBCSkyState S = BCAlmanac::Compute(FDateTime(Y, M, D, H, Mi));
		const FMatrix Q = BCAlmanac::StarRotation(S.SiderealTime).M;
		const double Ra = 101.3 * M_PI / 180, De = -16.7 * M_PI / 180, A = cos(De) * cos(Ra), B = -cos(De) * sin(Ra), C = sin(De);
		const FVector &X = Q.R[0], &Yy = Q.R[1], &Z = Q.R[2];
		const double N = A * X.X + B * Yy.X + C * Z.X, E = A * X.Y + B * Yy.Y + C * Z.Y, U = A * X.Z + B * Yy.Z + C * Z.Z;
		const double Det = X.X * (Yy.Y * Z.Z - Yy.Z * Z.Y) - X.Y * (Yy.X * Z.Z - Yy.Z * Z.X) + X.Z * (Yy.X * Z.Y - Yy.Y * Z.X);
		std::printf("%f %f %f %f %f %f %f %f %f %f %f %f\n", S.SunAltitude, atan2(S.Sun.Y, S.Sun.X) * 180 / M_PI, S.MoonAltitude, atan2(S.Moon.Y, S.Moon.X) * 180 / M_PI, S.MoonLit, S.Sunrise, S.Sunset, S.SunDistance, S.SiderealTime, Det, asin(U) * 180 / M_PI, atan2(E, N) * 180 / M_PI);
	}
}
