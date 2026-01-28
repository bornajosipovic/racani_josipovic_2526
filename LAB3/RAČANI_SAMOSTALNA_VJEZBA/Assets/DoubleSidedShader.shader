Shader "Custom/DoubleSided" {
    Properties {
        _Color ("Main Color", Color) = (0.1, 0.4, 0.8, 1)
    }
    SubShader {
        Tags { "RenderType"="Opaque" }
        // KLJUČNA LINIJA: Isključuje sakrivanje stražnje strane
        Cull Off 
        
        CGPROGRAM
        #pragma surface surf Standard
        struct Input { float2 uv_MainTex; };
        fixed4 _Color;
        void surf (Input IN, inout SurfaceOutputStandard o) {
            o.Albedo = _Color.rgb;
        }
        ENDCG
    }
    FallBack "Diffuse"
}