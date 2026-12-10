package com.bore2.game;

/** The creator's private, unsaved choices. Only a completed review may start a life. */
final class FamilyDraft {
    enum Page { BORE, DOG, REVIEW, REPLACE, DONE }
    final boolean replacing;
    private Page page=Page.BORE;
    private String name="Bore";
    private AvatarStyle style=AvatarStyle.defaults();
    private final FamilyDog original=FamilyDog.adoptable(0);
    private FamilyDog pet=original;
    private String dogName=original.name;
    private boolean together;

    FamilyDraft(boolean replacing){this.replacing=replacing;}
    Page page(){return page;}
    String name(){return name;}
    String dogName(){return dogName;}
    AvatarStyle style(){return style;}
    FamilyDog petPreview(){return pet;}
    FamilyDog dog(){return together?pet:null;}
    boolean changed(){
        return !name.equals("Bore")||style.encode()!=AvatarStyle.defaults().encode()||together||
            !dogName.equals(original.name)||pet.breed!=original.breed||pet.coat!=original.coat||
            pet.collar!=original.collar||pet.trait!=original.trait;
    }

    void typeName(String text){
        if(page==Page.BORE)name=text;
        else if(page==Page.DOG&&together)dogName=text;
    }
    void dress(int field,int choice){
        if(page==Page.BORE)style=style.with(field,choice);
    }
    void includeDog(boolean include){
        if(page==Page.DOG)together=include;
    }
    void customize(int breed,int coat,int collar,int trait){
        if(page!=Page.DOG||!together)return;
        FamilyDog next=pet.customize(pet.name,breed,coat,collar,trait);
        if(next!=null)pet=next;
    }
    boolean next(){
        switch(page){
            case BORE:
                String clean=AvatarStyle.cleanName(name,"");
                if(clean.isEmpty())return false;
                name=clean;page=Page.DOG;return true;
            case DOG:
                if(together){
                    FamilyDog next=pet.customize(dogName,pet.breed,pet.coat,pet.collar,pet.trait);
                    if(next==null)return false;
                    pet=next;dogName=pet.name;
                }
                page=Page.REVIEW;return true;
            case REVIEW:
                if(replacing){page=Page.REPLACE;return true;}
                return false;
            default:return false;
        }
    }
    boolean back(){
        switch(page){
            case DOG:page=Page.BORE;return true;
            case REVIEW:page=Page.DOG;return true;
            case REPLACE:page=Page.REVIEW;return true;
            default:return false;
        }
    }
    boolean ready(){
        return page==(replacing?Page.REPLACE:Page.REVIEW);
    }
    boolean start(){
        if(!ready())return false;
        page=Page.DONE;
        return true;
    }
}
