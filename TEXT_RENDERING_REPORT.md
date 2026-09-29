# テキスト描画エラー調査レポート

## 概要

FreeTypeで読み込んだ文字をOpenGLで描画する際、次の警告が出て、テキストが正しく表示されない問題を調査した。

```text
UNSUPPORTED (log once): POSSIBLE ISSUE: unit 0 GLD_TEXTURE_INDEX_2D is unloadable and bound to sampler type (Float) - using zero texture because texture unloadable
```

対処後、テキストの表示を確認した。

## 原因

主な原因は、FreeTypeから取得したglyph bitmapの幅または高さが0の状態で `glTexImage2D` に渡され、そのテクスチャを描画時にbindしていたこと。

調査時、`FT_Load_Char` の直後に幅と高さを出力すると、ASCIIコード0〜127がすべて `0x0` だった。`FT_New_Face` だけでは描画サイズは設定されないため、文字の読み込み前に `FT_Set_Pixel_Sizes` を呼ぶ必要があった。

pixel size設定後も、空白など描画する画素を持たないglyphはbitmapサイズが0になる。これらを通常の文字と同様にtexture化・描画すると、OpenGL側でサンプリングできないテクスチャとなり、警告の原因になる。

警告中の `sampler type (Float)` は、フラグメントシェーダーの `sampler2D` が浮動小数点系のテクスチャを読む型であることを示す。今回の構成では、shader側の `sampler2D text` と `GL_TEXTURE0` の組み合わせは整合しており、samplerの型違いが原因ではなかった。

## 対処

1. `FT_New_Face` の後、glyphを読む前に `FT_Set_Pixel_Sizes(face, 0, 48)` を設定した。48は使用するフォントサイズに合わせて変更する。
2. glyph bitmapの幅と高さが両方とも正の値の場合だけ、OpenGL textureを生成して `glTexImage2D` に渡す。
3. texture IDを0で初期化し、IDが0でないglyphだけ描画する。
4. bitmapを描画しないglyphでも `Advance` を使ってカーソル位置を進める。これにより空白が詰まらず、後続文字の位置を保てる。
5. 画面上の文字座標を使うため、文字用shader (`shaderChar`) に直交投影行列を設定する。

## 確認方法

`FT_Load_Char` の直後でコードとbitmap寸法を出力し、設定後に `A` などの通常文字が0より大きいサイズになることを確認する。空白などの0サイズglyphはtexture生成・描画を行わず、文字送りだけ行うことを確認する。

また、初期化時には `FT_Set_Pixel_Sizes` が成功していること、テキスト描画前に文字shaderが有効になっていること、samplerがtexture unit 0を参照していることを確認する。

## 日本語フォント利用時の注意

DotGothic16-Regularを使うこと自体はこのOpenGL警告の原因ではない。一方、現在の実装はコード0〜127だけを事前ロードし、`std::string` を1 byteずつ文字として処理するため、日本語UTF-8文字列は描画できない。日本語を描画するには、UTF-8をUnicodeコードポイントへ変換し、そのコードポイントをFreeTypeに渡してglyphを取得する必要がある。必要に応じてglyphのキャッシュも追加する。

## 結果

0サイズglyphのtexture生成・描画を避ける修正と文字shaderの投影行列設定により、テキストが画面に表示されることを確認した。