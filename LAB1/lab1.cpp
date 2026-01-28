#define GL_SILENCE_DEPRECATION

#include <vector>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <iostream>
#include <GLUT/glut.h>

#ifndef M_PI
#endif


struct Vektor3f {
    float x, y, z;

    Vektor3f(float _x = 0.0f, float _y = 0.0f, float _z = 0.0f)
        : x(_x), y(_y), z(_z) {}

    Vektor3f operator+(const Vektor3f& v) const {
        return Vektor3f(x + v.x, y + v.y, z + v.z);
    }

    Vektor3f operator*(float scalar) const {
        return Vektor3f(x * scalar, y * scalar, z * scalar);
    }

    float duljina() const {
        return std::sqrt(x * x + y * y + z * z);
    }

    Vektor3f normaliziran() const {
        float d = duljina();
        if (d == 0.0f) {
            return Vektor3f(0.0f, 0.0f, 0.0f);
        }
        return Vektor3f(x / d, y / d, z / d);
    }

    float dot(const Vektor3f& v) const {
        return x * v.x + y * v.y + z * v.z;
    }

    Vektor3f cross(const Vektor3f& v) const {
        return Vektor3f(
            y * v.z - v.y * z,
            z * v.x - v.z * x,
            x * v.y - v.x * y
        );
    }
};



std::vector<Vektor3f> kontrolneTocke;

std::vector<Vektor3f> objVrhovi;
std::vector<std::vector<int>> objPoligoni;

float vrijemeAnimacije = 0.0f;
const float BRZINA_ANIMACIJE = 0.005f;



bool ucitajKontrolneTocke(const std::string& imeDatoteke) {
    std::ifstream datoteka(imeDatoteke.c_str());
    if (!datoteka.is_open()) {
        std::cerr << "Nije moguće otvoriti datoteku s putanjom: " << imeDatoteke << std::endl;
        return false;
    }

    std::string redak;
    while (std::getline(datoteka, redak)) {
        std::stringstream ss(redak);
        float x, y, z;
        if (ss >> x >> y >> z) {
            kontrolneTocke.push_back(Vektor3f(x, y, z));
        }
    }
    datoteka.close();
    std::cout << "Učitano " << kontrolneTocke.size() << " kontrolnih točaka." << std::endl;
    return kontrolneTocke.size() >= 4;
}


bool ucitajObj(const std::string& imeDatoteke) {
    std::ifstream datoteka(imeDatoteke.c_str());
    if (!datoteka.is_open()) {
        std::cerr << "Nije moguće otvoriti .obj datoteku: " << imeDatoteke << std::endl;
        return false;
    }

    std::string redak;
    while (std::getline(datoteka, redak)) {
        std::stringstream ss(redak);
        std::string prefix;
        ss >> prefix;

        if (prefix == "v") {
            float x, y, z;
            if (ss >> x >> y >> z) {
                objVrhovi.push_back(Vektor3f(x, y, z));
            }
        } else if (prefix == "f") {
            std::vector<int> poligon;
            int indeks;
            std::string segment;
            while (ss >> segment) {
                std::stringstream ss_segment(segment);
                std::string indeks_str;
                std::getline(ss_segment, indeks_str, '/');
                std::stringstream ss_indeks(indeks_str);
                
                ss_indeks >> indeks;
                poligon.push_back(indeks - 1); 
            }
            objPoligoni.push_back(poligon);
        }
    }
    datoteka.close();
    std::cout << "Učitano " << objVrhovi.size() << " vrhova i " << objPoligoni.size() << " poligona." << std::endl;
    return !objVrhovi.empty() && !objPoligoni.empty();
}


Vektor3f izracunajPoložajNaKrivulji(int i, float t) {
    float t2 = t * t;
    float t3 = t2 * t;

    float B0 = (1.0f / 6.0f) * (-t3 + 3 * t2 - 3 * t + 1);
    float B1 = (1.0f / 6.0f) * ( 3 * t3 - 6 * t2 + 4);
    float B2 = (1.0f / 6.0f) * (-3 * t3 + 3 * t2 + 3 * t + 1);
    float B3 = (1.0f / 6.0f) * ( t3 );

    Vektor3f r0 = kontrolneTocke[i];
    Vektor3f r1 = kontrolneTocke[i + 1];
    Vektor3f r2 = kontrolneTocke[i + 2];
    Vektor3f r3 = kontrolneTocke[i + 3];

    return (r0 * B0) + (r1 * B1) + (r2 * B2) + (r3 * B3);
}



Vektor3f izracunajTangentu(int i, float t) {
    float t2 = t * t;

    float Bp0 = -0.5f * t2 + 1.0f * t - 0.5f;
    float Bp1 =  1.5f * t2 - 2.0f * t;
    float Bp2 = -1.5f * t2 + 1.0f * t + 0.5f;
    float Bp3 =  0.5f * t2;

    Vektor3f r0 = kontrolneTocke[i];
    Vektor3f r1 = kontrolneTocke[i + 1];
    Vektor3f r2 = kontrolneTocke[i + 2];
    Vektor3f r3 = kontrolneTocke[i + 3];

    return (r0 * Bp0) + (r1 * Bp1) + (r2 * Bp2) + (r3 * Bp3);
}



void iscrtajObjekt() {
    glColor3f(1.0f, 1.0f, 1.0f);
    for (size_t i = 0; i < objPoligoni.size(); ++i) {
        glBegin(GL_LINE_LOOP);
        for (size_t j = 0; j < objPoligoni[i].size(); ++j) {
            int indeksVrha = objPoligoni[i][j];
            glVertex3f(objVrhovi[indeksVrha].x, objVrhovi[indeksVrha].y, objVrhovi[indeksVrha].z);
        }
        glEnd();
    }
}

void iscrtajPutanjuITangente() {
    if (kontrolneTocke.empty()) return;

    int brojSegmenata = kontrolneTocke.size() - 3;
    if (brojSegmenata <= 0) return;

    glColor3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i < brojSegmenata; ++i) {
        for (float t = 0.0f; t <= 1.0f; t += 0.05f) {
            Vektor3f pozicija = izracunajPoložajNaKrivulji(i, t);
            glVertex3f(pozicija.x, pozicija.y, pozicija.z);
        }
        if (i == brojSegmenata - 1) {
             Vektor3f pozicija = izracunajPoložajNaKrivulji(i, 1.0f);
             glVertex3f(pozicija.x, pozicija.y, pozicija.z);
        }
    }
    glEnd();

    glColor3f(1.0f, 0.0f, 0.0f); 
    glBegin(GL_LINES);
    for (int i = 0; i < brojSegmenata; ++i) {
        for (float t = 0.0f; t <= 1.0f; t += 0.25f) { 
            Vektor3f p = izracunajPoložajNaKrivulji(i, t);
            Vektor3f e = izracunajTangentu(i, t);
            e = e.normaliziran();
            
            float faktor = 1.0f;
            Vektor3f krajTANGENTE = p + (e * faktor);

            glVertex3f(p.x, p.y, p.z);
            glVertex3f(krajTANGENTE.x, krajTANGENTE.y, krajTANGENTE.z);
        }
    }
    glEnd();
}


Vektor3f izracunajDruguDerivaciju(int i, float t) {
    float Bpp0 = -1.0f * t + 1.0f;
    float Bpp1 =  3.0f * t - 2.0f;
    float Bpp2 = -3.0f * t + 1.0f;
    float Bpp3 =  1.0f * t;

    Vektor3f r0 = kontrolneTocke[i];
    Vektor3f r1 = kontrolneTocke[i + 1];
    Vektor3f r2 = kontrolneTocke[i + 2];
    Vektor3f r3 = kontrolneTocke[i + 3];

    Vektor3f drugaDerivacija = (r0 * Bpp0) + (r1 * Bpp1) + (r2 * Bpp2) + (r3 * Bpp3);

    return drugaDerivacija;
}


void iscrtajAnimiraniObjekt() {
    if (kontrolneTocke.empty() || objVrhovi.empty()) return;

    int brojSegmenata = kontrolneTocke.size() - 3;
    if (brojSegmenata <= 0) return;
    
    int trenutni_i = (int)vrijemeAnimacije;
    float trenutni_t = vrijemeAnimacije - (float)trenutni_i;

    Vektor3f pozicija = izracunajPoložajNaKrivulji(trenutni_i, trenutni_t);
    Vektor3f e_cilj = izracunajTangentu(trenutni_i, trenutni_t);
    
    Vektor3f s_start = Vektor3f(0.0f, 0.0f, 1.0f); 
    Vektor3f s_norm = s_start.normaliziran();
    Vektor3f e_norm = e_cilj.normaliziran();
    
    Vektor3f osRotacije = s_norm.cross(e_norm);
    float cos_phi = s_norm.dot(e_norm);
    if (cos_phi > 1.0f) cos_phi = 1.0f;
    if (cos_phi < -1.0f) cos_phi = -1.0f;

    float kut_radijani = std::acos(cos_phi);
    float kut_stupnjevi = kut_radijani * 180.0f / M_PI;

    glPushMatrix(); 
        glTranslatef(pozicija.x, pozicija.y, pozicija.z);
        if (osRotacije.duljina() > 0.001f) {
            glRotatef(kut_stupnjevi, osRotacije.x, osRotacije.y, osRotacije.z);
        } else if (cos_phi < 0.0f) {
            glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
        }
        iscrtajObjekt();

    glPopMatrix();
}
void iscrtajAnimiraniObjekt_DCM() {
    if (kontrolneTocke.empty() || objVrhovi.empty()) return;

    int brojSegmenata = kontrolneTocke.size() - 3;
    if (brojSegmenata <= 0) return;
    
    
    int trenutni_i = (int)vrijemeAnimacije;
    float trenutni_t = vrijemeAnimacije - (float)trenutni_i;

    
    Vektor3f pozicija = izracunajPoložajNaKrivulji(trenutni_i, trenutni_t);
    Vektor3f w = izracunajTangentu(trenutni_i, trenutni_t).normaliziran(); 
    Vektor3f u; 
    Vektor3f v; 

    Vektor3f globalUp(0.0f, 1.0f, 0.0f);

    v = w.cross(globalUp); 

    
    if (v.duljina() < 0.001f) {
        
        
        Vektor3f globalRight(1.0f, 0.0f, 0.0f);
        u = w.cross(globalRight).normaliziran();
        v = u.cross(w).normaliziran(); 
    } else {
        
        v = v.normaliziran();
        u = v.cross(w).normaliziran(); 
    }

    
    GLfloat matrix[16] = {
         v.x,  v.y,  v.z, 0.0f,  
         u.x,  u.y,  u.z, 0.0f,  
        w.x, w.y, w.z, 0.0f,  
         0.0f, 0.0f, 0.0f, 1.0f   
    };
    
    
    glPushMatrix(); 
        glTranslatef(pozicija.x, pozicija.y, pozicija.z);
        glMultMatrixf(matrix);

        

        iscrtajObjekt();
    glPopMatrix();
}



void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    gluLookAt(10.0, 10.0, 100.0,
              10.0, 0.0, 10.5,
              0.0, 1.0, 0.0);
    iscrtajPutanjuITangente();
    iscrtajAnimiraniObjekt();
    glPushMatrix(); 
        glTranslatef(5.0f, 0.0f, 0.0f); 
        iscrtajAnimiraniObjekt_DCM(); 
    glPopMatrix(); 
    

    glutSwapBuffers();
}


void update(int value) {
    vrijemeAnimacije += BRZINA_ANIMACIJE;

    if (kontrolneTocke.size() > 0) {
        int brojSegmenata = kontrolneTocke.size() - 3;
        if (vrijemeAnimacije >= (float)brojSegmenata) {
            vrijemeAnimacije = 0.0f; 
        }
    } else {
        vrijemeAnimacije = 0.0f;
    }

    glutPostRedisplay(); 
    glutTimerFunc(16, update, 0); 
}


void init() {
    glClearColor(0.1f, 0.1f, 0.2f, 1.0f); 
    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, 1.0, 0.1, 200.0); 
    glMatrixMode(GL_MODELVIEW);
}




int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1600, 1600);
    glutCreateWindow("Vjezba 1 - Praćenje putanje (B-spline)");

    glutDisplayFunc(display);
    glutTimerFunc(16, update, 0); 
    init();

    
    if (!ucitajKontrolneTocke("putanja.txt")) {
        return 1;
    }
    if (!ucitajObj("f16.obj")) {
        return 1;
    }
    
    glutMainLoop();
    return 0;
}