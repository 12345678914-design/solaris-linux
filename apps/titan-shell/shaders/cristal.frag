#version 440
// Cristal líquido (gota) de Inti: hasta tres formas redondeadas que se unen
// con un cuello (mínimo suave), refracción del fondo en el borde, leve
// arcoíris, brillo especular arriba y rebote de luz abajo.
// Con 'conFondo' = 0 (el compositor ya desenfoca lo de detrás) no se pinta el
// fondo: solo el tinte translúcido y la luz del borde.
// Compilar: ./compilar.sh (deja cristal.frag.qsb, que va en resources.qrc).
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 tam;        // tamaño del item en px
    vec4 forma0;     // x, y, ancho, alto (px, dentro del item)
    vec4 forma1;
    vec4 forma2;
    vec4 radios;     // radio de cada forma y suavidad de la unión (px)
    float numFormas;
    vec2 origen;     // posición del item en la pantalla (px)
    vec2 pantalla;   // tamaño de la pantalla (px)
    float refraccion;
    float bisel;
    vec4 tinte;      // color y cuánto tapa
    float conFondo;
    float brillo;
};
layout(binding = 1) uniform sampler2D fondo;

float caja(vec2 p, vec4 f, float r)
{
    vec2 c = f.xy + f.zw * 0.5;
    r = min(r, min(f.z, f.w) * 0.5);
    vec2 q = abs(p - c) - f.zw * 0.5 + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

float unir(float a, float b, float k)
{
    if (k <= 0.0) return min(a, b);
    float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0);
    return mix(b, a, h) - k * h * (1.0 - h);
}

float forma(vec2 p)
{
    float d = caja(p, forma0, radios.x);
    if (numFormas > 1.5) d = unir(d, caja(p, forma1, radios.y), radios.w);
    if (numFormas > 2.5) d = unir(d, caja(p, forma2, radios.z), radios.w);
    return d;
}

void main()
{
    vec2 p = qt_TexCoord0 * tam;
    float d = forma(p);
    float a = clamp(0.5 - d, 0.0, 1.0);
    if (a <= 0.0) { fragColor = vec4(0.0); return; }

    vec2 g = vec2(forma(p + vec2(1.0, 0.0)) - forma(p - vec2(1.0, 0.0)),
                  forma(p + vec2(0.0, 1.0)) - forma(p - vec2(0.0, 1.0)));
    vec2 n = g / max(length(g), 1e-4);
    float e = max(-d, 0.0);
    float s = clamp(e / bisel, 0.0, 1.0);
    float desp = refraccion * pow(1.0 - s, 2.4);

    vec3 col;
    float alfa;
    if (conFondo > 0.5) {
        vec2 base = origen + p;
        vec3 m;
        m.r = texture(fondo, (base + n * desp * 1.14) / pantalla).r;
        m.g = texture(fondo, (base + n * desp) / pantalla).g;
        m.b = texture(fondo, (base + n * desp * 0.86) / pantalla).b;
        float l = dot(m, vec3(0.299, 0.587, 0.114));
        m = l + (m - l) * 1.3;                     // más color, como agua
        col = mix(m, tinte.rgb, tinte.a);
        alfa = 1.0;
    } else {
        col = tinte.rgb;
        alfa = tinte.a;
    }

    col += 0.09 * pow(1.0 - s, 3.0);              // el borde recoge luz
    float luz = dot(n, normalize(vec2(-0.45, -0.89)));
    float banda = exp(-e / 1.4);
    float esp = banda * (0.95 * pow(max(luz, 0.0), 1.6) + 0.4 * pow(max(-luz, 0.0), 1.6));
    esp += 0.10 * exp(-e / 7.0) * max(luz, 0.0);
    esp = clamp(esp * brillo, 0.0, 1.0);
    col = col + (1.0 - col) * esp;
    alfa = max(alfa, esp);

    alfa *= a * qt_Opacity;
    fragColor = vec4(clamp(col, 0.0, 1.0) * alfa, alfa);
}
