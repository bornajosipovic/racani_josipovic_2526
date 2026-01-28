using UnityEngine;
using System.Collections.Generic;

[RequireComponent(typeof(MeshFilter), typeof(MeshRenderer))]
public class SimpleCloth : MonoBehaviour
{
    [Header("Dimenzije Platna (Povećano)")]
    public int sirina = 40; 
    public int visina = 40;
    public float razmak = 0.12f; 

    [Header("Fizika i Stabilnost")]
    public float gravitacija = -18f;
    [Range(0.9f, 1f)] public float damping = 0.96f;
    public int krutost = 45; 

    [Header("Kugla i Clipping Fix")]
    public Transform sfera;
    public float skinThickness = 0.08f; 

    private Mesh mesh;
    private List<Node> tocke = new List<Node>();
    private List<Spring> veze = new List<Spring>();
    private Vector3[] vertices;
    private int[] triangles;

    class Node { public Vector3 trenutnaPos, staraPos; }
    class Spring { public Node A, B; public float duljina; }

    void Start() {
        mesh = new Mesh();
        mesh.indexFormat = UnityEngine.Rendering.IndexFormat.UInt32; 
        GetComponent<MeshFilter>().mesh = mesh;
        InicijalizirajSustav();
    }

    void InicijalizirajSustav() {
        tocke.Clear(); veze.Clear();
        float offsetIks = (sirina * razmak) / 2f;
        float offsetZet = (visina * razmak) / 2f;
        Vector3 startPivot = (sfera != null) ? sfera.position : transform.position;

        for (int y = 0; y < visina; y++) {
            for (int x = 0; x < sirina; x++) {
                
                Vector3 pos = startPivot + new Vector3(x * razmak - offsetIks, 3.0f, y * razmak - offsetZet);
                tocke.Add(new Node { trenutnaPos = pos, staraPos = pos });
            }
        }

        List<int> triList = new List<int>();
        for (int y = 0; y < visina - 1; y++) {
            for (int x = 0; x < sirina - 1; x++) {
                int i = y * sirina + x;
                triList.Add(i); triList.Add(i + sirina); triList.Add(i + 1);
                triList.Add(i + 1); triList.Add(i + sirina); triList.Add(i + sirina + 1);
                
                veze.Add(new Spring { A = tocke[i], B = tocke[i+1], duljina = razmak });
                veze.Add(new Spring { A = tocke[i], B = tocke[i+sirina], duljina = razmak });
            }
        }
        triangles = triList.ToArray();
        vertices = new Vector3[tocke.Count];
    }

    void FixedUpdate() {
        if (sfera == null) return;
        float dt = Time.fixedDeltaTime;
        
        float R = (sfera.localScale.x / 2f) + skinThickness;

        foreach (var n in tocke) {
            Vector3 vel = (n.trenutnaPos - n.staraPos) * damping;
            n.staraPos = n.trenutnaPos;
            n.trenutnaPos += vel + new Vector3(0, gravitacija, 0) * dt * dt;
        }

        for (int i = 0; i < krutost; i++) {
            foreach (var s in veze) {
                Vector3 diff = s.B.trenutnaPos - s.A.trenutnaPos;
                float d = diff.magnitude;
                if (d == 0) continue;
                float r = (d - s.duljina) / d;
                Vector3 p = diff * 0.5f * r;
                s.A.trenutnaPos += p;
                s.B.trenutnaPos -= p;
            }

            foreach (var n in tocke) {
                float dist = Vector3.Distance(n.trenutnaPos, sfera.position);
                if (dist < R) {
                    Vector3 dir = (n.trenutnaPos - sfera.position).normalized;
                    n.trenutnaPos = sfera.position + dir * R;
                    n.staraPos = n.trenutnaPos; 
                }
            }
        }
    }

    void Update() {
        for (int i = 0; i < tocke.Count; i++) 
            vertices[i] = transform.InverseTransformPoint(tocke[i].trenutnaPos);

        mesh.vertices = vertices;
        mesh.triangles = triangles;
        mesh.RecalculateNormals();
        mesh.RecalculateBounds(); 
    }
}